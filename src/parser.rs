use std::env::var;

use crate::{
    ast::{
        Expr,
        ExprKind::{self, Nil},
        Stmt, StmtKind, Type, TypeKind,
    },
    token::{Token, TokenKind},
};

pub struct Parser {
    tokens: Vec<Token>,
    index: usize,
}

impl Parser {
    pub fn new(tokens: Vec<Token>) -> Parser {
        Parser { tokens, index: 0 }
    }

    fn has_next(&self) -> bool {
        self.index < self.tokens.len() - 1
    }

    fn curr(&self) -> Option<Token> {
        self.tokens.get(self.index).cloned()
    }

    fn take_advance(&mut self) -> Token {
        self.advance();
        self.tokens.get(self.index - 1).unwrap().to_owned()
    }

    fn advance(&mut self) {
        self.index += 1;
    }

    fn match_kind(&self, kinds: &'static [TokenKind]) -> bool {
        if self.index >= self.tokens.len() {
            return false;
        }
        let curr = self.curr().unwrap();
        for kind in kinds {
            if curr.kind == *kind {
                return true;
            }
        }

        false
    }

    fn match_statement_separator(&self) -> bool {
        self.match_kind(&[TokenKind::Newline, TokenKind::Semicolon])
    }

    fn match_list_separator(&mut self) -> bool {
        self.match_kind(&[TokenKind::Newline, TokenKind::Comma])
    }

    fn expect(&mut self, kind: &'static [TokenKind]) -> Token {
        if self.match_kind(kind) {
            self.take_advance()
        } else {
            todo!("expecting {:?} {:?}", kind, self.curr().unwrap())
        }
    }

    fn expect_statement_separator(&mut self) {
        if !self.match_statement_separator() {
            todo!(
                "expecting semicolon or newline for terminating statements {:?}",
                self.curr().unwrap()
            )
        }
        self.take_advance();
    }

    fn expect_list_separator(&mut self) {
        if !self.match_list_separator() {
            todo!(
                "expecting comma or newline for separating list items {:?}",
                self.curr().unwrap()
            )
        }
        self.take_advance();
    }

    pub fn parse(&mut self) -> Vec<Stmt> {
        self.statement_list()
    }

    fn statement_list(&mut self) -> Vec<Stmt> {
        let mut stmts: Vec<Stmt> = Vec::new();
        while self.has_next() {
            if self.match_kind(&[TokenKind::RCurly]) {
                break; // TODO: softcode this
            }
            let stmt = self.statement();
            stmts.push(stmt);
            self.expect_statement_separator();
        }

        stmts
    }

    fn statement(&mut self) -> Stmt {
        if self.has_next() {
            let tok = self.curr().unwrap();
            return match tok.kind {
                TokenKind::Var => self.var_statement(),
                TokenKind::Print => self.print_statement(), // TODO! Dont do this
                TokenKind::Fun => self.fun_statement(),
                TokenKind::Return => self.return_statement(),
                _ => Stmt {
                    kind: StmtKind::Expr(Box::new(self.expression())),
                    token: tok,
                }, // _ => todo!("statement not implemented yet {:?} ", tok),
            };
        };
        todo!("Statement invalid")
    }

    fn return_statement(&mut self) -> Stmt {
        let ret_tok = self.take_advance();
        let mut exprs: Vec<Expr> = Vec::new();

        while self.has_next() {
            exprs.push(self.expression());
            if self.match_statement_separator() {
                break;
            }
            self.expect(&[TokenKind::Comma]);
        }

        Stmt {
            kind: StmtKind::Return(exprs),
            token: ret_tok,
        }
    }

    fn fun_statement(&mut self) -> Stmt {
        self.advance();
        let id = self.expect(&[TokenKind::Identifier]);

        let mut params: Vec<(Token, Type)> = Vec::new();

        self.expect(&[TokenKind::LParen]);
        while self.has_next() && !self.match_kind(&[TokenKind::RParen]) {
            let param_id = self.expect(&[TokenKind::Identifier]);
            let param_type = self.type_primary();

            params.push((param_id, param_type));
            if self.match_kind(&[TokenKind::RParen]) {
                break;
            }
            self.expect_list_separator();
        }
        self.expect(&[TokenKind::RParen]);

        let return_type = self.type_primary();

        self.expect(&[TokenKind::LCurly]);
        let stmts: Vec<Stmt> = self.statement_list();
        self.expect(&[TokenKind::RCurly]);

        Stmt {
            kind: StmtKind::Fun {
                params,
                return_type: Box::new(return_type),
                block: stmts,
            },
            token: id,
        }
    }

    fn type_primary(&mut self) -> Type {
        if !self.has_next() {
            todo!("Type primary see nothing")
        };

        let token = self.take_advance();

        let kind = match token.kind {
            TokenKind::Identifier => TypeKind::Int,
            kind => todo!("Type kind primary {:?}", kind),
        };

        Type { kind, token }
    }

    fn print_statement(&mut self) -> Stmt {
        let print_tok = self.take_advance();
        let expr = self.expression();

        Stmt {
            kind: StmtKind::Print(Box::new(expr)),
            token: print_tok,
        }
    }

    fn var_statement(&mut self) -> Stmt {
        let var_tok = self.take_advance();
        let id_tok = self.expect(&[TokenKind::Identifier]);

        self.expect(&[TokenKind::Equal]);

        let expr = self.expression();

        Stmt {
            kind: StmtKind::Var(id_tok, Box::new(expr)),
            token: var_tok,
        }
    }

    pub fn expression(&mut self) -> Expr {
        let mut expr = self.term();

        while let Some(curr) = self.curr() {
            expr = match curr.kind {
                TokenKind::If => self.if_expr(expr),
                _ => return expr,
            }
        }

        expr
    }

    fn if_expr(&mut self, expr: Expr) -> Expr {
        let if_tok = self.expect(&[TokenKind::If]);
        let cond = self.expression();

        self.expect(&[TokenKind::Else]);
        let else_then = self.expression();

        Expr {
            kind: ExprKind::If {
                then: Box::new(expr),
                cond: Box::new(cond),
                els: Box::new(else_then),
            },
            token: if_tok,
        }
    }

    fn term(&mut self) -> Expr {
        let mut expr = self.factor();

        while self.match_kind(&[TokenKind::Plus, TokenKind::Minus]) {
            let op = self.take_advance();
            let right = self.factor();
            expr = Expr {
                kind: ExprKind::BinOp {
                    left: Box::new(expr),
                    right: Box::new(right),
                },
                token: op,
            }
        }

        expr
    }

    fn factor(&mut self) -> Expr {
        let mut expr = self.unary();

        while self.match_kind(&[TokenKind::Star, TokenKind::Slash, TokenKind::Modulus]) {
            let op = self.take_advance();
            let right = self.unary();
            expr = Expr {
                kind: ExprKind::BinOp {
                    left: Box::new(expr),
                    right: Box::new(right),
                },
                token: op,
            }
        }

        expr
    }

    fn unary(&mut self) -> Expr {
        if self.match_kind(&[TokenKind::Minus, TokenKind::Not]) {
            let op = self.take_advance();
            let inner = self.unary();
            Expr {
                kind: ExprKind::UnaryOp(Box::new(inner)),
                token: op,
            }
        } else {
            self.post_fix()
        }
    }

    fn post_fix(&mut self) -> Expr {
        let mut expr = self.primary();

        'outer: while self.has_next() {
            let tok = self.curr().unwrap();
            expr = match tok.kind {
                TokenKind::LParen => self.fun_call(expr),
                _ => break 'outer,
            };
        }

        expr
    }

    fn expression_list(&mut self) -> Vec<Expr> {
        let mut exprs: Vec<Expr> = Vec::new();
        while self.has_next() {
            let expr = self.expression();
            exprs.push(expr);
            if self.match_kind(&[TokenKind::RParen]) {
                break; // TODO: softcode this
            }
            self.expect_list_separator();
        }

        exprs
    }

    fn fun_call(&mut self, expr: Expr) -> Expr {
        let rparen = self.take_advance();
        let exprs = self.expression_list();
        self.expect(&[TokenKind::RParen]);

        Expr {
            kind: ExprKind::FunCall {
                name: Box::new(expr),
                args: exprs,
            },
            token: rparen,
        }
    }

    fn primary(&mut self) -> Expr {
        let Some(token) = self.curr() else {
            todo!("Primary see nothing")
        };

        self.advance();

        match token.kind {
            TokenKind::IntLiteral => Expr {
                kind: ExprKind::IntLiteral,
                token,
            },
            TokenKind::BoolLiteral => Expr {
                kind: ExprKind::BoolLiteral,
                token,
            },
            TokenKind::Identifier => Expr {
                kind: ExprKind::Identifier,
                token,
            },
            TokenKind::LParen => {
                let expr = self.expression();
                self.expect(&[TokenKind::RParen]);
                Expr {
                    kind: ExprKind::Grouping(Box::new(expr)),
                    token,
                }
            }
            _ => todo!("Primary token kind"),
        }
    }
}
