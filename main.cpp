#define cimg_use_jpeg
#define cimg_OS 1

#include <iostream> 
#include <cmath>
#include <functional>
#include "cimg/CImg.h"

using namespace std;
using namespace cimg_library;

struct Point {
    float x, y;
    Point(float x = 0, float y = 0) : x(x), y(y) {}
};

Point quadraticBezierPoint(const Point& P0, const Point& P1, const Point& P2, float t) {
    float u = 1 - t;
    float uu = u * u;
    float tt = t * t;
    
    return Point(
        uu * P0.x + 2 * u * t * P1.x + tt * P2.x,
        uu * P0.y + 2 * u * t * P1.y + tt * P2.y
    );
}

Point cubicBezierPoint(const Point& P0, const Point& P1, const Point& P2, const Point& P3, float t) {
    float u = 1 - t;
    float uu = u * u;
    float uuu = uu * u;
    float tt = t * t;
    float ttt = tt * t;
    
    return Point(
        uuu * P0.x + 3 * uu * t * P1.x + 3 * u * tt * P2.x + ttt * P3.x,
        uuu * P0.y + 3 * uu * t * P1.y + 3 * u * tt * P2.y + ttt * P3.y
    );
}


void drawPoint(CImg<unsigned char>& img, const Point& p, int size, 
               const unsigned char color[], bool withBorder = true) {
    if (withBorder) {
        unsigned char black[] = {0, 0, 0};
        img.draw_circle((int)p.x, (int)p.y, size + 1, black);
    }
    img.draw_circle((int)p.x, (int)p.y, size, color);
}

void drawLine(CImg<unsigned char>& img, const Point& p1, const Point& p2,
              const unsigned char color[], float thickness = 1.0f) {
    img.draw_line((int)p1.x, (int)p1.y, (int)p2.x, (int)p2.y, color, thickness);
}

void drawQuadSpline(CImg<unsigned char>& img, const std::vector<Point>& vertices,
                         int segmentsPerCurve, 
                         bool drawVertices,
                         bool drawControlLines) {
    
    if (vertices.size() < 2) return;
    
    unsigned char curveColor[] = {0, 150, 255};
    unsigned char vertexColor[] = {255, 0, 0};   
    unsigned char controlColor[] = {0, 255, 0};   
    
    if (drawVertices) {
        for (const auto& vertex : vertices) {
            drawPoint(img, vertex, 6, vertexColor, true);
        }
    }
    
    for (size_t i = 0; i + 2 < vertices.size(); i += 2) {
        Point P0 = vertices[i];
        Point P1 = vertices[i + 1];
        Point P2 = vertices[i + 2];
        if (drawControlLines) {
            drawLine(img, P0, P1, controlColor, 0.5f);
            drawLine(img, P1, P2, controlColor, 0.5f);
        }
        
        Point prevPoint = P0;
        for (int j = 1; j <= segmentsPerCurve; j++) {
            float t = (float)j / segmentsPerCurve;
            Point currentPoint = quadraticBezierPoint(P0, P1, P2, t);
            
            drawLine(img, prevPoint, currentPoint, curveColor, 2.0f);
            prevPoint = currentPoint;
        }
    }
}

void drawCubicSpline(CImg<unsigned char>& img, const std::vector<Point>& vertices,
                     int segmentsPerCurve,
                     bool drawVertices,
                     bool drawControlLines) {
    
    if (vertices.size() < 2) return;
    
    unsigned char curveColor[] = {0, 150, 255};
    unsigned char vertexColor[] = {255, 0, 0};   
    unsigned char controlColor[] = {0, 255, 0};  

    
    if (drawVertices) {
        for (const auto& vertex : vertices) {
            drawPoint(img, vertex, 6, vertexColor, true);
        }
    }
    
    for (size_t i = 0; i + 3 < vertices.size(); i += 3) {
        Point P0 = vertices[i];
        Point P1 = vertices[i + 1];
        Point P2 = vertices[i + 2];
        Point P3 = vertices[i + 3];
        
        if (drawControlLines) {
            drawLine(img, P0, P1, controlColor, 0.5f);
            drawLine(img, P1, P2, controlColor, 0.5f);
            drawLine(img, P2, P3, controlColor, 0.5f);
        }
        
        Point prevPoint = P0;
        for (int j = 1; j <= segmentsPerCurve; j++) {
            float t = (float)j / segmentsPerCurve;
            Point currentPoint = cubicBezierPoint(P0, P1, P2, P3, t);
            
            drawLine(img, prevPoint, currentPoint, curveColor, 2.5f);
            prevPoint = currentPoint;
        }
    }
}

int main() {
    CImg<unsigned char> img(1000, 1000, 1, 3, 0);
    CImgDisplay display(img, "", 0);
    
    std::vector<Point> vertices;
    int selectedVertex = -1;
    int segments = 10;
    bool cubic = false;
    bool showControlPoints = true;
    bool showControlLines = TrueColor;
    
    while (!display.is_closed()) {
        img.fill(0);

        if(cubic) {
            drawCubicSpline(img, vertices, segments, showControlPoints, showControlLines);
        }
        else {
            drawQuadSpline(img, vertices, segments, showControlPoints, showControlLines);
        }
        
        if (display.button() & 1) { 
            int mx = display.mouse_x();
            int my = display.mouse_y();
            
            if (selectedVertex == -1) {
                bool clickedOnVertex = false;
                for (size_t i = 0; i < vertices.size(); i++) {
                    float dx = mx - vertices[i].x;
                    float dy = my - vertices[i].y;
                    if (dx * dx + dy * dy <= 64) { 
                        selectedVertex = i;
                        clickedOnVertex = true;
                        break;
                    }
                }
                
                if (!clickedOnVertex) {
                    vertices.emplace_back(mx, my);
                }
            } else {
                vertices[selectedVertex].x = mx;
                vertices[selectedVertex].y = my;
            }
        } else if (display.button() & 2) {
            int mx = display.mouse_x();
            int my = display.mouse_y();
            
            for (size_t i = 0; i < vertices.size(); i++) {
                float dx = mx - vertices[i].x;
                float dy = my - vertices[i].y;
                if (dx * dx + dy * dy <= 64) {
                    vertices.erase(vertices.begin() + i);
                    break;
                }
            }
            selectedVertex = -1;
        } else {
            selectedVertex = -1;
        }
        
        if (display.is_keySPACE()) {
            showControlPoints = !showControlPoints;
            showControlLines = showControlPoints;
            display.wait();
        }

        if (display.is_keyC()) {
            cubic = !cubic;
            display.wait();
        }

        if (display.is_keyARROWUP()) {
            segments++;
            display.wait();
        }
        
        if (display.is_keyARROWDOWN()) {
            if(segments > 1) segments--;
            display.wait();
        }

        if (display.is_keyR()) {
            vertices.clear();
        }
        
        display.display(img);
        display.wait(20);
    }

    img.save_pnm_p3("output.pnm");
    
    return 0;
}