use crate::{
    ast::{Ast::{self}, AstPool, AstRef}, token::{Kind, Token},
};

pub struct Parser {
    pub pool: AstPool,
    tokens: Vec<Token>,
    index: usize,
}

impl Parser {
    pub fn new(tokens: Vec<Token>) -> Parser {
        Parser {
            pool: AstPool::new(),
            tokens,
            index: 0,
        }
    }

    pub fn parse(&mut self) -> AstRef {
        self.term()
    }

    pub fn curr(&self) -> Option<&Token> {
        self.tokens.get(self.index)
    }

    pub fn advance(&mut self) {
        self.index += 1;
    }

    pub fn match_kind(&self, kinds: &[Kind]) -> bool {
        if self.tokens.len() < self.index {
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

    fn term(&mut self) -> AstRef {
        let mut expr = self.primary();

        if self.match_kind(&[Kind::Plus, Kind::Minus]) {
            let op = self.curr().unwrap().clone();
            self.advance();
            let right = self.primary();
            expr = self.pool.add(Ast::BinOp {
                left: expr,
                op,
                right,
            });
        }

        expr
    }

    fn primary(&mut self) -> AstRef {
        let Some(t) = self.curr() else {
            unimplemented!()
        };

        let node = match t.kind {
            Kind::IntLiteral => Ast::IntLiteral(t.clone()),
            _ => unimplemented!()
        };

        self.advance();
        self.pool.add(node)
    }
}
