#include <stdint.h>
#include <math.h>
#include <tvga.h>
#include <printf.h>
#include <counter_nmi.h>
#include <m68681_uart.h>

// assume NMI counter is set to 100Hz


// calling ROM functions is slow as hell (not if cache enabled, but cache is a bit broken currently)
// Also ROM functions are compiled with -Os, not -O3 !

volatile uint8_t* graphics_mem = (volatile uint8_t*)0x0A0000;

void draw_pixel(int x, int y, uint8_t color) {
    if (x < 0 || x >= 320 || y < 0 || y >= 200) return;
    graphics_mem[y * 320 + x] = color;
}

void draw_line(int x0, int y0, int x1, int y1, uint8_t color) {
    int dx = (x1 > x0) ? (x1 - x0) : (x0 - x1);
    int sx = (x0 < x1) ? 1 : -1;
    int dy = -((y1 > y0) ? (y1 - y0) : (y0 - y1));
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx + dy, e2;

    while (1) {
        draw_pixel(x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}


static int oldScreenVerts[8][2];
static int hasOldFrame = 0; // Flag to know if we have old positions

// Draw the cube edges with the specified color (0=black to erase, or any color index)
static void draw_cube_edges(int screenVerts[8][2], uint8_t color) {
    // 12 edges defined by vertex pairs
    int edges[12][2] = {
        {0,1},{1,2},{2,3},{3,0},  // bottom face
        {4,5},{5,6},{6,7},{7,4},  // top face
        {0,4},{1,5},{2,6},{3,7}   // vertical edges
    };
    for (int e = 0; e < 12; e++) {
        int v1 = edges[e][0];
        int v2 = edges[e][1];
        draw_line(screenVerts[v1][0], screenVerts[v1][1],
                  screenVerts[v2][0], screenVerts[v2][1], color);
    }
}

// Rotate around X, then Y, then project to screen
static void transform_vertex(double x, double y, double z, double angleX, double angleY,
                             int* sx, int* sy) 
{
    // Rotate around X axis
    // y' = y cos(ax) - z sin(ax)
    // z' = y sin(ax) + z cos(ax)
    double tempY = y * cos(angleX) - z * sin(angleX);
    double tempZ = y * sin(angleX) + z * cos(angleX);
    double tempX = x;

    // Rotate around Y axis
    // x' = x cos(ay) + z sin(ay)
    // z' = -x sin(ay) + z cos(ay)
    double xRot = tempX * cos(angleY) + tempZ * sin(angleY);
    double zRot = -tempX * sin(angleY) + tempZ * cos(angleY);
    double yRot = tempY;

    // Simple perspective projection
    int centerX = 160, centerY = 100;
    double scale = 1.0 / (zRot / 200.0 + 1.5);
    *sx = (int)(xRot * scale) + centerX;
    *sy = (int)(yRot * scale) + centerY;
}

static void draw_cube(double angleX, double angleY, uint8_t color) {
    // 8 vertices of a cube centered at origin
    double size = 130.0;
    double half = size / 2.0;
    double verts[8][3] = {
        {-half, -half, -half},
        { half, -half, -half},
        { half,  half, -half},
        {-half,  half, -half},
        {-half, -half,  half},
        { half, -half,  half},
        { half,  half,  half},
        {-half,  half,  half}
    };

    int screenVerts[8][2];
    // Transform each vertex
    for (int i = 0; i < 8; i++) {
        transform_vertex(
            verts[i][0], verts[i][1], verts[i][2],
            angleX, angleY,
            &screenVerts[i][0], &screenVerts[i][1]
        );
    }

    // Erase old edges if we have a previous frame
    if (hasOldFrame) {
        draw_cube_edges(oldScreenVerts, 0); // draw black lines to erase
    }

    // Draw new edges
    draw_cube_edges(screenVerts, color); // choose color index 0xF

    // Store current edges for next frame erasing
    for (int i = 0; i < 8; i++) {
        oldScreenVerts[i][0] = screenVerts[i][0];
        oldScreenVerts[i][1] = screenVerts[i][1];
    }
    hasOldFrame = 1;
}

int main(void) {
    printf("3D cube!\n");

    TVGA_tty_save_state();

    TVGA_set_mode_13h();
    
    TVGA_fill_rect(0, 0, 320, 200, 0); // clear

    TVGA_draw_text(0,0,"maniek86\n486 SBC\n3D Cube!", 7, 1);


    double angleX = 0.0;
    double angleY = 0.0; // For horizontal rotation
    uint8_t color = 0x20; // cycle color 0x20 to 0x37
    uint32_t frame_c = 0; // Frame counter
    uint32_t nmi_cnt_copy = counter_nmi_get();

    while (1) {
    
        if(nmi_cnt_copy < counter_nmi_get()) nmi_cnt_copy++; // don't skip a count in loop

        static uint32_t last_nmi;
        if(nmi_cnt_copy % 2 == 0 && nmi_cnt_copy != last_nmi) { // 50Hz
            last_nmi = nmi_cnt_copy; 
            // Increment angles
            angleX += 0.015;
            angleY += 0.025;

            // Draw rotating cube (erasing old frame only, not entire screen)
            draw_cube(angleX, angleY, color);

            frame_c++;

        }

        static uint32_t last_nmi2 = 0;
        // change color every 0.1s
        if(nmi_cnt_copy % 20 == 0 && nmi_cnt_copy != last_nmi2) { // 4Hz
            last_nmi2 = nmi_cnt_copy; 
            color++;
            if (color > 0x37) {
                color = 0x20;
            }

            if(uart_available()) {
                char c = uart_getc();
                if(c==0x03) break; // ctrl+c
            }
        }

    }

    TVGA_set_mode_03h();
    TVGA_tty_restore_state();
    printf("Goodbye!\n");

    return 0;
}