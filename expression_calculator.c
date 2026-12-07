/*
 * Expression Calculator Using Stack
 * Language: C
 * Data structure: Manually implemented array-based stack
 *
 * Supported:
 *   - decimal and integer operands
 *   - binary operators: +, -, *, /, ^
 *   - unary + and - (for example: -5 + 2, 2^(-3))
 *   - parentheses
 *
 * Notes:
 *   - ^ means exponentiation, not bitwise XOR.
 *   - Implicit multiplication (for example 2(3+4)) is not supported.
 *   - Division by zero and invalid expressions are reported.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <errno.h>

#define STACK_CAPACITY 256
#define INPUT_CAPACITY 512
#define POSTFIX_CAPACITY 2048

typedef struct {
    double items[STACK_CAPACITY];
    int top;
} NumberStack;

typedef struct {
    char items[STACK_CAPACITY];
    int top;
} OperatorStack;

void initNumberStack(NumberStack *s) { s->top = -1; }
void initOperatorStack(OperatorStack *s) { s->top = -1; }

int isNumberStackEmpty(const NumberStack *s) { return s->top == -1; }
int isOperatorStackEmpty(const OperatorStack *s) { return s->top == -1; }

int pushNumber(NumberStack *s, double value) {
    if (s->top >= STACK_CAPACITY - 1) return 0;
    s->items[++s->top] = value;
    return 1;
}

int popNumber(NumberStack *s, double *value) {
    if (isNumberStackEmpty(s)) return 0;
    *value = s->items[s->top--];
    return 1;
}

int pushOperator(OperatorStack *s, char op) {
    if (s->top >= STACK_CAPACITY - 1) return 0;
    s->items[++s->top] = op;
    return 1;
}

int popOperator(OperatorStack *s, char *op) {
    if (isOperatorStackEmpty(s)) return 0;
    *op = s->items[s->top--];
    return 1;
}

char peekOperator(const OperatorStack *s) {
    return isOperatorStackEmpty(s) ? '\0' : s->items[s->top];
}

int precedence(char op) {
    if (op == '^') return 4;
    if (op == 'N' || op == 'P') return 3; /* unary minus / plus */
    if (op == '*' || op == '/') return 2;
    if (op == '+' || op == '-') return 1;
    return 0;
}

int isRightAssociative(char op) {
    return op == '^' || op == 'N' || op == 'P';
}

int appendToken(char *out, size_t capacity, const char *token) {
    size_t used = strlen(out);
    size_t needed = strlen(token);
    if (used + needed + 2 >= capacity) return 0;
    if (used > 0) out[used++] = ' ';
    memcpy(out + used, token, needed + 1);
    return 1;
}

int appendOperatorToken(char *out, size_t capacity, char op) {
    char token[3];
    if (op == 'N') strcpy(token, "u-");
    else if (op == 'P') strcpy(token, "u+");
    else {
        token[0] = op;
        token[1] = '\0';
    }
    return appendToken(out, capacity, token);
}

/* Convert infix expression to postfix using the operator stack. */
int infixToPostfix(const char *infix, char *postfix, size_t capacity) {
    OperatorStack operators;
    const char *p = infix;
    int expectOperand = 1;
    int sawToken = 0;

    initOperatorStack(&operators);
    postfix[0] = '\0';

    while (*p) {
        if (isspace((unsigned char)*p)) {
            p++;
            continue;
        }

        if (isdigit((unsigned char)*p) || *p == '.') {
            char *end;
            double value;
            char number[64];
            size_t length;

            if (!expectOperand) return 0; /* missing operator */
            errno = 0;
            value = strtod(p, &end);
            if (end == p || errno == ERANGE || !isfinite(value)) return 0;
            length = (size_t)(end - p);
            if (length >= sizeof(number)) return 0;
            memcpy(number, p, length);
            number[length] = '\0';

            if (!appendToken(postfix, capacity, number)) return 0;
            p = end;
            expectOperand = 0;
            sawToken = 1;
            continue;
        }

        if (*p == '(') {
            if (!expectOperand || !pushOperator(&operators, '(')) return 0;
            p++;
            expectOperand = 1;
            sawToken = 1;
            continue;
        }

        if (*p == ')') {
            char top;
            if (expectOperand) return 0;
            while (!isOperatorStackEmpty(&operators) &&
                   peekOperator(&operators) != '(') {
                popOperator(&operators, &top);
                if (!appendOperatorToken(postfix, capacity, top)) return 0;
            }
            if (isOperatorStackEmpty(&operators)) return 0; /* unmatched ')' */
            popOperator(&operators, &top); /* discard '(' */
            p++;
            /* Apply unary operators immediately outside the closed group. */
            while (!isOperatorStackEmpty(&operators) &&
                   (peekOperator(&operators) == 'N' ||
                    peekOperator(&operators) == 'P')) {
                popOperator(&operators, &top);
                if (!appendOperatorToken(postfix, capacity, top)) return 0;
            }
            expectOperand = 0;
            continue;
        }

        if (strchr("+-*/^", *p)) {
            char incoming = *p;
            char top;
            if (expectOperand) {
                if (incoming != '+' && incoming != '-') return 0;
                incoming = (incoming == '-') ? 'N' : 'P';
                if (!pushOperator(&operators, incoming)) return 0;
            } else {
                while (!isOperatorStackEmpty(&operators) &&
                       peekOperator(&operators) != '(') {
                    top = peekOperator(&operators);
                    if (precedence(top) > precedence(incoming) ||
                        (precedence(top) == precedence(incoming) &&
                         !isRightAssociative(incoming))) {
                        popOperator(&operators, &top);
                        if (!appendOperatorToken(postfix, capacity, top)) return 0;
                    } else {
                        break;
                    }
                }
                if (!pushOperator(&operators, incoming)) return 0;
                expectOperand = 1;
            }
            p++;
            sawToken = 1;
            continue;
        }

        return 0; /* invalid character */
    }

    if (!sawToken || expectOperand) return 0;

    while (!isOperatorStackEmpty(&operators)) {
        char top;
        popOperator(&operators, &top);
        if (top == '(') return 0; /* unmatched '(' */
        if (!appendOperatorToken(postfix, capacity, top)) return 0;
    }
    return 1;
}

/* Evaluate a space-separated postfix expression using the number stack. */
int evaluatePostfix(const char *postfix, double *answer) {
    NumberStack values;
    char copy[POSTFIX_CAPACITY];
    char *token;

    initNumberStack(&values);
    if (strlen(postfix) >= sizeof(copy)) return 0;
    strcpy(copy, postfix);

    token = strtok(copy, " ");
    while (token != NULL) {
        if (strcmp(token, "u-") == 0 || strcmp(token, "u+") == 0) {
            double a, result;
            if (!popNumber(&values, &a)) return 0;
            result = (token[1] == '-') ? -a : a;
            if (!isfinite(result) || !pushNumber(&values, result)) return 0;
        } else if (strlen(token) == 1 && strchr("+-*/^", token[0])) {
            double a, b, result;
            char op = token[0];

            if (!popNumber(&values, &b) || !popNumber(&values, &a)) return 0;

            switch (op) {
                case '+': result = a + b; break;
                case '-': result = a - b; break;
                case '*': result = a * b; break;
                case '/':
                    if (b == 0.0) return 0;
                    result = a / b;
                    break;
                case '^': result = pow(a, b); break;
                default: return 0;
            }
            if (!isfinite(result) || !pushNumber(&values, result)) return 0;
        } else {
            char *end;
            double value;
            errno = 0;
            value = strtod(token, &end);
            if (end == token || *end != '\0' || errno == ERANGE ||
                !isfinite(value) || !pushNumber(&values, value)) return 0;
        }
        token = strtok(NULL, " ");
    }

    if (values.top != 0) return 0; /* extra operands or malformed expression */
    return popNumber(&values, answer);
}

void showMenu(void) {
    printf("\n========== EXPRESSION CALCULATOR ==========\n");
    printf("1. Evaluate an infix expression\n");
    printf("2. Show supported operators\n");
    printf("0. Exit\n");
    printf("===========================================\n");
    printf("Enter choice: ");
}

int main(void) {
    char input[INPUT_CAPACITY];
    char postfix[POSTFIX_CAPACITY];
    int choice;

    while (1) {
        showMenu();
        if (scanf("%d", &choice) != 1) {
            printf("Invalid menu input. Please enter a number.\n");
            return 0;
        }
        getchar(); /* consume newline */

        if (choice == 0) {
            printf("Thank you for using the calculator.\n");
            break;
        } else if (choice == 2) {
            printf("Operators: +  -  *  /  ^ and parentheses ( )\n");
            printf("Unary + and - are supported. ^ means exponentiation.\n");
            printf("Example: -(12 + 3) * 2^3\n");
        } else if (choice == 1) {
            double result;
            printf("Enter infix expression: ");
            if (fgets(input, sizeof(input), stdin) == NULL) {
                printf("Unable to read expression.\n");
                continue;
            }
            input[strcspn(input, "\n")] = '\0';

            if (!infixToPostfix(input, postfix, sizeof(postfix))) {
                printf("Error: invalid expression or expression too long.\n");
                continue;
            }

            if (!evaluatePostfix(postfix, &result)) {
                printf("Error: cannot evaluate expression (check operands, division by zero, or numeric range).\n");
                continue;
            }

            printf("Postfix: %s\n", postfix);
            printf("Result : %.10g\n", result);
        } else {
            printf("Invalid choice. Try again.\n");
        }
    }
    return 0;
}
