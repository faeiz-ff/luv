use crate::{
    ast::{Expr, ExprKind, Stmt, StmtKind},
    token::{Token, TokenKind},
};

#[derive(Debug)]
pub struct Compiler<'a> {
    src: &'a str,
}

impl<'a> Compiler<'a> {
    pub fn new(src: &'a str) -> Self {
        Self { src }
    }

    fn extract(&self, tok: Token) -> String {
        self.src[tok.start..tok.end].to_string()
    }

    pub fn walk_stmt_list(&mut self, li: Vec<Stmt>) -> String {
        let mut s = li
            .into_iter()
            .map(|stmt| self.walk_stmt(stmt))
            .collect::<Vec<String>>()
            .join(";\n");
        s.push_str(";\n");
        s
    }

    pub fn walk_expr_list(&mut self, li: Vec<Expr>) -> String {
        li.into_iter()
            .map(|expr| self.walk_expr(expr))
            .collect::<Vec<String>>()
            .join(", ")
    }

    pub fn walk_stmt(&mut self, root: Stmt) -> String {
        match root.kind {
            StmtKind::Var(id, expr) => {
                format!("int {} = {}", self.extract(id), self.walk_expr(*expr))
            }
            StmtKind::Print(expr) => {
                format!("printf(\"%d\\n\", {})", self.walk_expr(*expr))
            }
            StmtKind::Fun {
                params,
                return_type,
                block,
            } => {
                let params = params
                    .into_iter()
                    .map(|(id, _)| {
                        // TODO: Process types
                        let tok = self.extract(id);
                        format!("{} {}", String::from("int"), tok)
                    })
                    .collect::<Vec<String>>()
                    .join(", ");
                format!(
                    "{} {}({}) {{ \n {} \n}}",
                    self.extract(return_type.token),
                    self.extract(root.token),
                    params,
                    self.walk_stmt_list(block)
                )
            }
            StmtKind::Return(exprs) => {
                let expr = exprs.get(0).unwrap().clone();
                let expr = self.walk_expr(expr);
                format!("return {}", expr)
            }
            StmtKind::Expr(expr) => format!("{}", self.walk_expr(*expr)),
            _ => todo!("Walk stmt"),
        }
    }

    pub fn walk_expr(&mut self, root: Expr) -> String {
        match root.kind {
            ExprKind::IntLiteral | ExprKind::BoolLiteral | ExprKind::Identifier => {
                format!("{}", self.extract(root.token))
            }
            ExprKind::Grouping(expr) => {
                format!("({})", self.walk_expr(*expr))
            }
            ExprKind::BinOp { left, right } => {
                format!(
                    "{} {} {}",
                    self.walk_expr(*left),
                    self.extract(root.token),
                    self.walk_expr(*right)
                )
            }
            ExprKind::UnaryOp(expr) => {
                format!("{}{}", self.walk_expr(*expr), self.extract(root.token))
            }
            ExprKind::If { cond, then, els } => {
                format!(
                    "({}) ? ({}) : ({})",
                    self.walk_expr(*cond),
                    self.walk_expr(*then),
                    self.walk_expr(*els)
                )
            }
            ExprKind::FunCall { name, args } => {
                let name = self.walk_expr(*name);
                let args = self.walk_expr_list(args);
                format!("{}({})", name, args)
            }
            _ => todo!("walk() kind"),
        }
    }
}
