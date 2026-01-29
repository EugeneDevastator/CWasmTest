typedef unsigned long size_t;

#define WIDTH 256
#define HEIGHT 256
#define MAX_NODES 32
#define MAX_EXPR_LEN 256

typedef struct {
    int type; // 0=function, 1=add
    int input1, input2;
    int active;
    char expression[MAX_EXPR_LEN];
} Node;

static Node nodes[MAX_NODES];
static float outputs[MAX_NODES][WIDTH * HEIGHT];
static unsigned char display_buffer[WIDTH * HEIGHT * 4];
static int node_count = 0;

// Provide strlen with EXACT signature the compiler expects
size_t strlen(const char* str) {
    size_t len = 0;
    while (str[len]) len++;
    return len;
}

// String functions
void str_copy(char* dest, const char* src) {
    int i = 0;
    while (src[i]) {
        dest[i] = src[i];
        i++;
    }
    dest[i] = 0;
}

// Math functions
float my_sin(float x) {
    while (x > 3.14159f) x -= 6.28318f;
    while (x < -3.14159f) x += 6.28318f;
    float x2 = x * x;
    return x - (x2 * x) / 6.0f + (x2 * x2 * x) / 120.0f;
}

float my_cos(float x) {
    return my_sin(x + 1.5708f);
}

// Token types
typedef enum {
    TOKEN_NUMBER,
    TOKEN_X,
    TOKEN_Y,
    TOKEN_SIN,
    TOKEN_COS,
    TOKEN_PLUS,
    TOKEN_MINUS,
    TOKEN_MULTIPLY,
    TOKEN_DIVIDE,
    TOKEN_LPAREN,
    TOKEN_RPAREN,
    TOKEN_END,
    TOKEN_ERROR
} TokenType;

typedef struct {
    TokenType type;
    float value;
} Token;

// Simple tokenizer
Token get_next_token(const char** expr) {
    Token token = {TOKEN_ERROR, 0.0f};
    
    // Skip whitespace
    while (**expr == ' ' || **expr == '\t') (*expr)++;
    
    if (**expr == '\0') {
        token.type = TOKEN_END;
        return token;
    }
    
    char c = **expr;
    
    // Numbers
    if (c >= '0' && c <= '9') {
        float value = 0.0f;
        while (**expr >= '0' && **expr <= '9') {
            value = value * 10.0f + (**expr - '0');
            (*expr)++;
        }
        if (**expr == '.') {
            (*expr)++;
            float decimal = 0.1f;
            while (**expr >= '0' && **expr <= '9') {
                value += (**expr - '0') * decimal;
                decimal *= 0.1f;
                (*expr)++;
            }
        }
        token.type = TOKEN_NUMBER;
        token.value = value;
        return token;
    }
    
    // Single character tokens
    switch (c) {
        case '+': token.type = TOKEN_PLUS; (*expr)++; break;
        case '-': token.type = TOKEN_MINUS; (*expr)++; break;
        case '*': token.type = TOKEN_MULTIPLY; (*expr)++; break;
        case '/': token.type = TOKEN_DIVIDE; (*expr)++; break;
        case '(': token.type = TOKEN_LPAREN; (*expr)++; break;
        case ')': token.type = TOKEN_RPAREN; (*expr)++; break;
        case 'x': token.type = TOKEN_X; (*expr)++; break;
        case 'y': token.type = TOKEN_Y; (*expr)++; break;
        default:
            // Check for functions
            if (c == 's' && (*expr)[1] == 'i' && (*expr)[2] == 'n') {
                token.type = TOKEN_SIN;
                *expr += 3;
            } else if (c == 'c' && (*expr)[1] == 'o' && (*expr)[2] == 's') {
                token.type = TOKEN_COS;
                *expr += 3;
            } else {
                token.type = TOKEN_ERROR;
            }
            break;
    }
    
    return token;
}

// Forward declarations
float parse_expression(const char** expr, float x, float y);
float parse_term(const char** expr, float x, float y);
float parse_factor(const char** expr, float x, float y);

// Parse factor (numbers, variables, functions, parentheses)
float parse_factor(const char** expr, float x, float y) {
    Token token = get_next_token(expr);
    
    switch (token.type) {
        case TOKEN_NUMBER:
            return token.value;
            
        case TOKEN_X:
            return x / WIDTH;
            
        case TOKEN_Y:
            return y / HEIGHT;
            
        case TOKEN_SIN: {
            Token lparen = get_next_token(expr);
            if (lparen.type != TOKEN_LPAREN) return 0.0f;
            float arg = parse_expression(expr, x, y);
            Token rparen = get_next_token(expr);
            if (rparen.type != TOKEN_RPAREN) return 0.0f;
            return my_sin(arg * 6.28318f);
        }
        
        case TOKEN_COS: {
            Token lparen = get_next_token(expr);
            if (lparen.type != TOKEN_LPAREN) return 0.0f;
            float arg = parse_expression(expr, x, y);
            Token rparen = get_next_token(expr);
            if (rparen.type != TOKEN_RPAREN) return 0.0f;
            return my_cos(arg * 6.28318f);
        }
        
        case TOKEN_LPAREN: {
            float result = parse_expression(expr, x, y);
            Token rparen = get_next_token(expr);
            if (rparen.type != TOKEN_RPAREN) return 0.0f;
            return result;
        }
        
        case TOKEN_MINUS: {
            return -parse_factor(expr, x, y);
        }
        
        default:
            return 0.0f;
    }
}

// Parse term (multiplication and division)
float parse_term(const char** expr, float x, float y) {
    float result = parse_factor(expr, x, y);
    
    const char* saved_pos = *expr;
    Token token = get_next_token(expr);
    
    while (token.type == TOKEN_MULTIPLY || token.type == TOKEN_DIVIDE) {
        if (token.type == TOKEN_MULTIPLY) {
            result *= parse_factor(expr, x, y);
        } else {
            float divisor = parse_factor(expr, x, y);
            if (divisor != 0.0f) result /= divisor;
        }
        
        saved_pos = *expr;
        token = get_next_token(expr);
    }
    
    *expr = saved_pos; // Put back the token we didn't use
    return result;
}

// Parse expression (addition and subtraction)
float parse_expression(const char** expr, float x, float y) {
    float result = parse_term(expr, x, y);
    
    const char* saved_pos = *expr;
    Token token = get_next_token(expr);
    
    while (token.type == TOKEN_PLUS || token.type == TOKEN_MINUS) {
        if (token.type == TOKEN_PLUS) {
            result += parse_term(expr, x, y);
        } else {
            result -= parse_term(expr, x, y);
        }
        
        saved_pos = *expr;
        token = get_next_token(expr);
    }
    
    *expr = saved_pos; // Put back the token we didn't use
    return result;
}

// Main expression evaluator
float eval_expr(const char* expr, float x, float y) {
    const char* expr_ptr = expr;
    float result = parse_expression(&expr_ptr, x, y);
    
    // Normalize to 0-1 range
    result = (result + 1.0f) * 0.5f;
    return result > 1.0f ? 1.0f : (result < 0.0f ? 0.0f : result);
}

void evaluate_function_node(int node_id) {
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            int idx = y * WIDTH + x;
            outputs[node_id][idx] = eval_expr(nodes[node_id].expression, (float)x, (float)y);
        }
    }
}

void evaluate_add_node(int node_id) {
    for (int i = 0; i < WIDTH * HEIGHT; i++) {
        float val = outputs[nodes[node_id].input1][i] + outputs[nodes[node_id].input2][i];
        outputs[node_id][i] = val > 1.0f ? 1.0f : val;
    }
}

// WASM exports
__attribute__((export_name("init")))
void init() {
    node_count = 0;
}

__attribute__((export_name("create_function_node")))
int create_function_node(const char* expression) {
    if (node_count >= MAX_NODES) return -1;
    
    nodes[node_count].type = 0;
    nodes[node_count].active = 1;
    str_copy(nodes[node_count].expression, expression);
    
    evaluate_function_node(node_count);
    
    return node_count++;
}

__attribute__((export_name("create_add_node")))
int create_add_node(int input1, int input2) {
    if (node_count >= MAX_NODES) return -1;
    if (input1 >= node_count || input2 >= node_count) return -1;
    
    nodes[node_count].type = 1;
    nodes[node_count].active = 1;
    nodes[node_count].input1 = input1;
    nodes[node_count].input2 = input2;
    
    evaluate_add_node(node_count);
    
    return node_count++;
}

__attribute__((export_name("update_function_node")))
void update_function_node(int node_id, const char* expression) {
    if (node_id >= node_count || nodes[node_id].type != 0) return;
    
    str_copy(nodes[node_id].expression, expression);
    evaluate_function_node(node_id);
    
    // Re-evaluate dependent nodes
    for (int i = node_id + 1; i < node_count; i++) {
        if (nodes[i].type == 1) {
            if (nodes[i].input1 == node_id || nodes[i].input2 == node_id) {
                evaluate_add_node(i);
            }
        }
    }
}

__attribute__((export_name("render_node")))
void render_node(int node_id) {
    if (node_id >= node_count) return;
    
    for (int i = 0; i < WIDTH * HEIGHT; i++) {
        unsigned char val = (unsigned char)(outputs[node_id][i] * 255);
        display_buffer[i * 4] = val;
        display_buffer[i * 4 + 1] = val;
        display_buffer[i * 4 + 2] = val;
        display_buffer[i * 4 + 3] = 255;
    }
}

__attribute__((export_name("get_display_ptr")))
unsigned char* get_display_ptr() {
    return display_buffer;
}

__attribute__((export_name("get_width")))
int get_width() { return WIDTH; }

__attribute__((export_name("get_height")))
int get_height() { return HEIGHT; }

__attribute__((export_name("get_node_count")))
int get_node_count() { return node_count; }
