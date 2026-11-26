use crate::token::Token;

#[derive(Debug, Clone)]
pub enum ExprKind {
    Nil,
    IntLiteral,
    BoolLiteral,
    Identifier,
    Grouping(Box<Expr>),
    UnaryOp(Box<Expr>),
    BinOp {
        left: Box<Expr>,
        right: Box<Expr>,
    },
    If {
        cond: Box<Expr>,
        then: Box<Expr>,
        els: Box<Expr>,
    },
    FunCall {
        name: Box<Expr>,
        args: Vec<Expr>,
    },
}

#[derive(Debug, Clone)]
pub struct Expr {
    pub kind: ExprKind,
    pub token: Token,
}

#[derive(Debug)]
pub enum StmtKind {
    Var(Token, Box<Expr>), // TODO! Explicit Typing
    Print(Box<Expr>),
    Fun {
        // generics
        params: Vec<(Token, Type)>,
        return_type: Box<Type>, // TODO: Named retvals
        block: Vec<Stmt>,
    },
    Return(Vec<Expr>),
    Expr(Box<Expr>),
}

#[derive(Debug)]
pub struct Stmt {
    pub kind: StmtKind,
    pub token: Token,
}

#[derive(Debug)]
pub enum TypeKind {
    Int,
}

#[derive(Debug)]
pub struct Type {
    pub kind: TypeKind,
    pub token: Token,
}
