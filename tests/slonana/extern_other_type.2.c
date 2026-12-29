// A later or earlier file declares a global with a smaller type than its definition (blst BLS12_381_G1).
typedef struct { int x, y; } affine_t;
extern const affine_t G;
int peek(void) { return G.x * 10 + G.y; }
