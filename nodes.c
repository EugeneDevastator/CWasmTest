#define WIDTH 256
#define HEIGHT 256
#define MAX_NODES 32

typedef struct {
    int type; // 0=func, 1=add
    int func_id;
    int input1, input2;
} Node;

static Node nodes[MAX_NODES];
static float outputs[MAX_NODES][WIDTH * HEIGHT];
static unsigned char image_data[WIDTH * HEIGHT * 4];
static int node_count = 0;

// Simple math approximations
float my_sin(float x) {
    // Normalize to -PI to PI
    while (x > 3.14159f) x -= 6.28318f;
    while (x < -3.14159f) x += 6.28318f;
    
    float x2 = x * x;
    return x - (x2 * x) / 6.0f + (x2 * x2 * x) / 120.0f - (x2 * x2 * x2 * x) / 5040.0f;
}

float my_cos(float x) {
    return my_sin(x + 1.5708f); // sin(x + PI/2)
}

float my_sqrt(float x) {
    if (x <= 0) return 0;
    float guess = x * 0.5f;
    for (int i = 0; i < 8; i++) {
        guess = (guess + x / guess) * 0.5f;
    }
    return guess;
}

// Pattern generators
void generate_sine_wave(int node_id) {
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            int idx = y * WIDTH + x;
            float fx = (float)x * 0.05f;
            float fy = (float)y * 0.05f;
            float val = (my_sin(fx) + my_sin(fy)) * 0.25f + 0.5f;
            outputs[node_id][idx] = val > 1.0f ? 1.0f : (val < 0.0f ? 0.0f : val);
        }
    }
}

void generate_circle(int node_id) {
    float cx = WIDTH * 0.5f;
    float cy = HEIGHT * 0.5f;
    float radius = WIDTH * 0.3f;
    
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            int idx = y * WIDTH + x;
            float dx = (float)x - cx;
            float dy = (float)y - cy;
            float dist = my_sqrt(dx * dx + dy * dy);
            outputs[node_id][idx] = dist < radius ? 1.0f : 0.0f;
        }
    }
}

void generate_noise(int node_id) {
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            int idx = y * WIDTH + x;
            // Simple hash-based noise
            int hash = ((x * 73) + (y * 37) + (x * y * 13)) % 1000;
            outputs[node_id][idx] = (float)hash / 1000.0f;
        }
    }
}

void generate_gradient(int node_id) {
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            int idx = y * WIDTH + x;
            outputs[node_id][idx] = (float)x / (float)WIDTH;
        }
    }
}

void generate_checkerboard(int node_id) {
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            int idx = y * WIDTH + x;
            int check_x = x / 16;
            int check_y = y / 16;
            outputs[node_id][idx] = ((check_x + check_y) % 2) ? 1.0f : 0.0f;
        }
    }
}

void add_nodes(int node_id, int input1, int input2) {
    for (int i = 0; i < WIDTH * HEIGHT; i++) {
        float val = outputs[input1][i] + outputs[input2][i];
        outputs[node_id][i] = val > 1.0f ? 1.0f : val;
    }
}

void multiply_nodes(int node_id, int input1, int input2) {
    for (int i = 0; i < WIDTH * HEIGHT; i++) {
        outputs[node_id][i] = outputs[input1][i] * outputs[input2][i];
    }
}

// WASM exports
__attribute__((export_name("init")))
void init() {
    node_count = 0;
}

__attribute__((export_name("create_func")))
int create_func(int func_id) {
    if (node_count >= MAX_NODES) return -1;
    
    nodes[node_count].type = 0;
    nodes[node_count].func_id = func_id;
    
    switch(func_id) {
        case 0: generate_sine_wave(node_count); break;
        case 1: generate_circle(node_count); break;
        case 2: generate_noise(node_count); break;
        case 3: generate_gradient(node_count); break;
        case 4: generate_checkerboard(node_count); break;
        default: generate_sine_wave(node_count);
    }
    
    return node_count++;
}

__attribute__((export_name("create_add")))
int create_add(int input1, int input2) {
    if (node_count >= MAX_NODES) return -1;
    if (input1 >= node_count || input2 >= node_count || input1 < 0 || input2 < 0) return -1;
    
    nodes[node_count].type = 1;
    nodes[node_count].input1 = input1;
    nodes[node_count].input2 = input2;
    
    add_nodes(node_count, input1, input2);
    
    return node_count++;
}

__attribute__((export_name("create_multiply")))
int create_multiply(int input1, int input2) {
    if (node_count >= MAX_NODES) return -1;
    if (input1 >= node_count || input2 >= node_count || input1 < 0 || input2 < 0) return -1;
    
    nodes[node_count].type = 2;
    nodes[node_count].input1 = input1;
    nodes[node_count].input2 = input2;
    
    multiply_nodes(node_count, input1, input2);
    
    return node_count++;
}

__attribute__((export_name("render")))
void render(int node_id) {
    if (node_id >= node_count || node_id < 0) return;
    
    for (int i = 0; i < WIDTH * HEIGHT; i++) {
        unsigned char val = (unsigned char)(outputs[node_id][i] * 255);
        image_data[i * 4] = val;
        image_data[i * 4 + 1] = val;
        image_data[i * 4 + 2] = val;
        image_data[i * 4 + 3] = 255;
    }
}

__attribute__((export_name("get_image_ptr")))
unsigned char* get_image_ptr() {
    return image_data;
}

__attribute__((export_name("get_width")))
int get_width() { return WIDTH; }

__attribute__((export_name("get_height")))
int get_height() { return HEIGHT; }

__attribute__((export_name("get_node_count")))
int get_node_count() { return node_count; }
