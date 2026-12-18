```c++
#include <iostream>
using namespace std;

int main() {
    int a;
    int b;
    int rez;
    cin >> a;
    cin >> b;
    rez = a * b + a - b;
    cout << rez;
    return 0;
}
```

### MLP

```html
<program>           ::= #include <iostream> using namepace std; int main() { <instr_list> return 0; };
<instr_list>        ::= <instr>; | <instr>; <instr_list>
<instr>             ::= <instr_declare> | <instr_atr> | <instr_cin> | <instr_cout>

<instr_declare>     ::= <type> <ID>
<instr_cin>         ::= cin >> <ID>
<instr_cin>         ::= cout << <ID>
<instr_atr>         ::= <ID> = <expr>
<expr>              ::= <operand> | <operand> <expr_type> <expr>

<expr_type>         ::= + | - | *
<operand>           ::= <ID> | <CONST>

<ID>                ::= [a-zA-Z_]+
<operand>           ::= [1-9][0-9]+ | 0
```