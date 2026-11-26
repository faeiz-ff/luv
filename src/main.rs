mod ast;
mod compiler;
mod lexer;
mod parser;
mod token;
use std::fs::File;
use std::io::Write;

use lexer::Lexer;

use crate::compiler::Compiler;
use crate::parser::Parser;

fn write_stuff(file: &mut File, thing: String) -> Result<(), std::io::Error> {
    writeln!(file, "#include <stdio.h>")?;
    // writeln!(file, "#include <stdint.h>")?;
    // writeln!(file, "#include <stdbool.h>")?;
    writeln!(file)?;
    writeln!(file, "{}", thing)?;

    Ok(())
}

fn main() -> Result<(), std::io::Error> {
    let code = "
            fun mult(a int, b int) int {
                return a * b
            }

            fun factorial(n int) int {
                return mult(n , factorial(n - 1)) if n else 1
            }

            fun main() int {
                print(factorial(mult(1, 4)))
            }
        ";

    // println!("{}", code);
    let mut l = Lexer::from(code);
    let toks = l.lex_all().unwrap();
    //
    // for (i, p) in &mut toks.iter().enumerate() {
    //     println!("{}. {:?}", i, p);
    // }
    //
    let mut p = Parser::new(toks);
    let root = p.parse();

    // println!("{:#?}", root);

    let mut file = File::create("./artifacts/main.c")?;
    let mut w = Compiler::new(code);
    let res = w.walk_stmt_list(root);
    write_stuff(&mut file, res)
}
