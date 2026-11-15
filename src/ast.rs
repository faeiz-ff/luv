use crate::token::Token;

#[derive(Debug, Clone, Copy)]
pub struct AstRef(usize);

#[derive(Debug)]
pub enum Ast {
    BinOp {
        left: AstRef,
        op: Token,
        right: AstRef,
    },

    IntLiteral(Token),
}

pub struct AstPool(pub Vec<Ast>);

impl AstPool {
    pub fn new() -> AstPool {
        AstPool(vec![])
    }

    pub fn add(&mut self, ast: Ast) -> AstRef {
        self.0.push(ast);
        AstRef(self.0.len())
    }

    pub fn get_mut(&mut self, r: AstRef) -> Option<&mut Ast> {
        self.0.get_mut(r.0 as usize)
    }

    pub fn get(&self, r: AstRef) -> Option<&Ast> {
        self.0.get(r.0 as usize)
    }
}
