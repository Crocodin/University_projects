## The idea of the language is to write a song


### Declaration of Variables
In this language, you can declare variables by using the `Everything reminds me of` statement followed by the ID. This will be a int variable. Verse form Eliot Smith of the same name.

```html
Everything reminds me of tulip    // this declares a variable named tulip of type int
```

### Read a Variable
For this I will modify the verse 'I watched you live to have my fun' from 'Valentine' by Fiona Apple into: `I watched` followed by the variable name enclosed in `become something else`. This will read the value of the variable.

```html
I watched tulip become something else    // this reads the value of the variable tulip
``` 

### To write a Variable
To write a variable you write `How did I ever find` followed by the variable name. This will write the value of the variable. Song: 'Left Handed Kisses' by Andrew Bird

```html
How did I ever find tulip    // this writes the value of the variable tulip
```

### Attribution Operation
This will be combined with the attribution operation that being `Why would` followed by the ID and `say`. Song: 'The lost Sky' by Jesca Hoop

```html
Why would daisy be tulip 
```

### Arithmetic Operations
1. Addition and Subtraction: addition will be made with love. The '+' operation will be transformed in `loves` and the '-' operation will be transformed in `hates`. Song: 'Love is a Battlefield' by Pat Benatar

2. Multiplication and Division: the multiplication will be made with `is gaining` and the division with `is losing`. Song: 'Don't Speak' by No Doubt 

### Example

```html
Everything reminds me of memory
Everything reminds me of happiness

I watched memory become something else
I watched happiness become something else

How did I ever find memory loves happiness

Everything reminds me of you
Why would you be memory is losing happiness  
```


## MLP

```html
<start_of_song>         ::= <list_of_verses>
<list_of_verses>        ::= <verse> | <verse> <list_of_verses>
<verse>                 ::= <declaration> | <read_variable> | <write_variable> | <assignment>
<declaration>           ::= "Everything reminds me of" <ID>
<read_variable>         ::= "I watched" <ID> "become something else"
<write_variable>        ::= "How did I ever find" <ID>
<assignment>            ::= "Why would" <ID> "be" <expression_list>
<expression_list>       ::= <term> <arithmetic_op> <expression_list> | <term>
<arithmetic_op>         ::= "loves" | "hates" | "is gaining" | "is losing"
<term>                  ::= <ID> | <INTEGER>
<INTEGER>               ::= [0-9]+
<ID>                    ::= [a-zA-Z_]*
```