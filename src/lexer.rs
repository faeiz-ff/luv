use crate::token::{Token, TokenKind};

pub struct Lexer<'a> {
    src: &'a str,
    line: usize,
    pos: usize,
    insert_newline: bool,
}

#[derive(Debug)]
pub enum LexerError {
    NumberIdentifier,
    UnknownSymbol,
}

impl<'a> Lexer<'a> {
    pub fn from(src: &'a str) -> Self {
        if !src.is_ascii() {
            unimplemented!("Can only lex ascii chars");
        }

        Self {
            src,
            line: 1,
            pos: 0,
            insert_newline: false,
        }
    }

    fn eof(&self) -> Token {
        Token {
            kind: TokenKind::Eof,
            line: self.line,
            start: self.pos,
            end: self.pos + 1,
        }
    }

    fn advance(&mut self) {
        self.pos += 1;
        if let Some(c) = self.curr()
            && c == b'\n'
        {
            self.line += 1
        }
    }

    fn curr(&self) -> Option<u8> {
        if self.pos < self.src.len() {
            Some(self.src.as_bytes()[self.pos])
        } else {
            None
        }
    }

    fn peek(&self) -> Option<u8> {
        if self.pos + 1 < self.src.len() {
            Some(self.src.as_bytes()[self.pos + 1])
        } else {
            None
        }
    }

    fn peek_match(&self, ch: u8, th: TokenKind, el: TokenKind) -> TokenKind {
        let Some(peek) = self.peek() else {
            return el;
        };
        if peek == ch { th } else { el }
    }

    fn lex_number(&mut self) -> Result<Token, LexerError> {
        let start = self.pos;
        let mut is_float = false;

        'outer: while let Some(c) = self.curr() {
            if c.is_ascii_alphabetic() {
                return Err(LexerError::NumberIdentifier);
            }
            match c {
                b'0'..=b'9' | b'_' => {}
                b'.' if !is_float => is_float = true,
                _ => break 'outer,
            }
            self.advance();
        }

        return Ok(Token {
            kind: if is_float {
                TokenKind::FloatLiteral
            } else {
                TokenKind::IntLiteral
            },
            line: self.line,
            start,
            end: self.pos,
        });
    }

    fn lex_keyword(&self, start: usize) -> Option<TokenKind> {
        let lexeme = &self.src[start..self.pos];
        let kind = match lexeme {
            "if" => TokenKind::If,
            "or" => TokenKind::Or,
            "let" => TokenKind::Let,
            "var" => TokenKind::Var,
            "for" => TokenKind::For,
            "use" => TokenKind::Use,
            "try" => TokenKind::Try,
            "mod" => TokenKind::Mod,
            "fun" => TokenKind::Fun,
            "nil" => TokenKind::Nil,
            "and" => TokenKind::And,
            "not" => TokenKind::Not,
            "enum" => TokenKind::Enum,
            "unit" => TokenKind::Unit,
            "elif" => TokenKind::Elif,
            "else" => TokenKind::Else,
            "true" | "false" => TokenKind::BoolLiteral,
            "union" => TokenKind::Union,
            "break" => TokenKind::Break,
            "defer" => TokenKind::Defer,
            "print" => TokenKind::Print,
            "struct" => TokenKind::Struct,
            "return" => TokenKind::Return,
            "continue" => TokenKind::Continue,
            _ => return None,
        };

        Some(kind)
    }

    fn lex_id(&mut self) -> Token {
        let start = self.pos;

        while let Some(c) = self.curr()
            && (c.is_ascii_alphabetic() || c == b'_')
        {
            self.advance();
        }

        let kind = match self.lex_keyword(start) {
            Some(kind) => kind,
            None => TokenKind::Identifier,
        };

        Token {
            kind,
            line: self.line,
            start,
            end: self.pos,
        }
    }

    fn lex_symbols(&mut self) -> Result<Token, LexerError> {
        let start = self.pos;

        let Some(ch) = self.curr() else {
            return Ok(self.eof());
        };

        let kind = match ch {
            b'+' => self.peek_match(b'=', TokenKind::PlusEqual, TokenKind::Plus),
            b'-' => self.peek_match(b'=', TokenKind::MinusEqual, TokenKind::Minus),
            b'*' => self.peek_match(b'=', TokenKind::StarEqual, TokenKind::Star),
            b'/' => self.peek_match(b'=', TokenKind::SlashEqual, TokenKind::Slash),
            b'=' => self.peek_match(b'=', TokenKind::EqualEqual, TokenKind::Equal),
            b'%' => self.peek_match(b'=', TokenKind::ModulusEqual, TokenKind::Modulus),
            b'<' => self.peek_match(b'=', TokenKind::LAngleEqual, TokenKind::LAngle),
            b'>' => self.peek_match(b'=', TokenKind::RAngleEqual, TokenKind::RAngle),
            b'!' => self.peek_match(b'=', TokenKind::BangEqual, TokenKind::Bang),
            b'.' => self.peek_match(b'.', TokenKind::DotDot, TokenKind::Dot),
            b'&' => TokenKind::Ampersand,
            b';' => TokenKind::Semicolon,
            b',' => TokenKind::Comma,
            b'\n' => TokenKind::Newline,
            b'(' => TokenKind::LParen,
            b')' => TokenKind::RParen,
            b'{' => TokenKind::LCurly,
            b'}' => TokenKind::RCurly,
            b'[' => TokenKind::LSquare,
            b']' => TokenKind::RSquare,
            _ => return Err(LexerError::UnknownSymbol),
        };

        self.advance();

        Ok(Token {
            kind,
            line: self.line,
            start,
            end: self.pos,
        })
    }

    fn skip_whitespace(&mut self) {
        while let Some(c) = self.curr()
            && matches!(c, b' ' | b'\t' | b'\r')
        {
            self.advance();
        }
    }

    fn skip_comments(&mut self) {
        if let (Some(c), Some(d)) = (self.curr(), self.peek())
            && c == b'/'
            && d == b'/'
        {
            self.advance();
            self.advance();
        } else {
            return;
        }
        while let Some(c) = self.curr()
            && c != b'\n'
        {
            self.advance();
        }
        self.skip_whitespace();
    }

    fn can_insert_newline(&self, kind: &TokenKind) -> bool {
        matches!(
            kind,
            TokenKind::Identifier
                | TokenKind::IntLiteral
                | TokenKind::BoolLiteral
                | TokenKind::RParen
                | TokenKind::RCurly
                | TokenKind::RSquare
        )
    }

    pub fn lex(&mut self) -> Result<Token, LexerError> {
        self.skip_whitespace();
        self.skip_comments();

        let Some(mut ch) = self.curr() else {
            return Ok(self.eof());
        };

        while ch == b'\n' && !self.insert_newline {
            self.advance();
            self.skip_whitespace();
            self.skip_comments();
            ch = match self.curr() {
                Some(ch) => ch,
                None => return Ok(self.eof()),
            }
        }

        let tok = match ch {
            b'0'..=b'9' => self.lex_number()?,
            b'A'..=b'Z' | b'a'..=b'z' => self.lex_id(),
            _ => self.lex_symbols()?,
        };

        self.insert_newline = self.can_insert_newline(&tok.kind);
        Ok(tok)
    }

    pub fn lex_all(&mut self) -> Result<Vec<Token>, LexerError> {
        let mut out: Vec<Token> = Vec::new();
        loop {
            let tok = self.lex()?;
            out.push(tok);
            if self.curr() == None {
                break;
            }
        }
        Ok(out)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use TokenKind::*;

    fn token_kinds(src: &str) -> Vec<TokenKind> {
        let mut l = Lexer::from(src);
        let mut out: Vec<TokenKind> = Vec::new();

        loop {
            let tok = l.lex().expect("Unexpected");
            if tok.kind == TokenKind::Eof {
                break;
            }
            out.push(tok.kind);
        }

        out
    }

    #[test]
    fn basic_functionality() {
        assert_eq!(
            token_kinds("1 + 2 + 3 + 4"),
            vec![
                IntLiteral, Plus, IntLiteral, Plus, IntLiteral, Plus, IntLiteral,
            ]
        )
    }

    #[test]
    fn can_insert_semicolon() {
        assert_eq!(
            token_kinds("\n { \n 123 \n 234 \n 345 \n }"),
            vec![
                LCurly, IntLiteral, Newline, IntLiteral, Newline, IntLiteral, Newline, RCurly
            ]
        )
    }

    #[test]
    fn can_not_insert_semicolon() {
        assert_eq!(
            token_kinds("1 + \n 2 , \n 3 + 4"),
            vec![
                IntLiteral, Plus, IntLiteral, Comma, IntLiteral, Plus, IntLiteral,
            ]
        )
    }
}
