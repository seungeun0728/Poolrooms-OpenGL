#define GL_SILENCE_DEPRECATION

#include <GLUT/glut.h>
#include <ImageIO/ImageIO.h>
#include <CoreGraphics/CoreGraphics.h>
#include <CoreFoundation/CoreFoundation.h>

#include <vector>
#include <cmath>
#include <cstdio>
#include <algorithm>
#include <string>
#include <fstream>
#include <filesystem>
#include <iomanip>
#include <locale>
#include <sstream>

namespace fs = std::filesystem;

const float PI = 3.14159265358979323846f;
const int BAR = 155;
const int SPLINE_STEPS = 32;

int W = 1200;
int H = 800;

struct SORPoint
{
    float x, y;
};

struct Vec3
{
    float x, y, z;
};

struct Button
{
    float x, y, w, h;
    int id;
};

std::vector<SORPoint> points;
std::vector<Button> buttons;

int selected = -1;
int slices = 180;
int color = 0;

int mode = 0;
int repeat = 1;
int uvRotation = 0;

bool smooth = true;

// 열린 곡선으로 시작
bool closed = false;

bool wire = false;
bool rotating = false;
bool flipModel = false;
bool flipUV = false;
bool lighting = false;

float rx = 15;
float ry = 35;
float zoom = 32;

int mx = 0;
int my = 0;

GLuint checker = 0;
GLuint external = 0;

std::string texturePath;
std::string status = "Ready - Open Profile";

float colors[7][3] =
{
    {0.8f, 0.8f, 0.82f},
    {1.0f, 0.45f, 0.65f},
    {0.9f, 0.2f, 0.2f},
    {1.0f, 0.8f, 0.2f},
    {0.3f, 0.8f, 0.45f},
    {0.3f, 0.55f, 1.0f},
    {0.65f, 0.4f, 0.9f}
};

float axis()
{
    return W * 0.125f;
}

float floorY()
{
    return 60;
}

int editorHeight()
{
    return std::max(1, H - BAR);
}

// ========================================
// 기본 화면 출력
// ========================================

void rect(float x, float y, float w, float h)
{
    glBegin(GL_QUADS);

    glVertex2f(x, y);
    glVertex2f(x+w, y);
    glVertex2f(x+w, y+h);
    glVertex2f(x, y+h);

    glEnd();
}

void text(float x, float y, const char* s)
{
    glRasterPos2f(x, y);

    while (*s)
    {
        glutBitmapCharacter(
            GLUT_BITMAP_HELVETICA_12,
            *s++
        );
    }
}

void setup2D(int w, int h)
{
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glDisable(GL_COLOR_MATERIAL);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    gluOrtho2D(0, w, 0, h);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// ========================================
// macOS 파일 선택
// ========================================

std::string runDialog(const char* command)
{
    FILE* pipe = popen(command, "r");

    if (!pipe)
        return "";

    char buf[4096];
    std::string result;

    while (fgets(buf, sizeof(buf), pipe))
        result += buf;

    int rc = pclose(pipe);

    if (rc != 0)
        return "";

    while (!result.empty() &&
          (result.back() == '\n' ||
           result.back() == '\r'))
    {
        result.pop_back();
    }

    return result;
}

std::string chooseImage()
{
    return runDialog(
        "/usr/bin/osascript -e "
        "'POSIX path of "
        "(choose file with prompt "
        "\"Select texture image\" "
        "of type {\"com.microsoft.bmp\", "
        "\"public.png\", \"public.jpeg\"})' "
        "2>/dev/null"
    );
}

std::string chooseFolder()
{
    return runDialog(
        "/usr/bin/osascript -e "
        "'POSIX path of "
        "(choose folder with prompt "
        "\"Select export folder\")' "
        "2>/dev/null"
    );
}

std::string chooseProfile()
{
    return runDialog(
        "/usr/bin/osascript -e "
        "'POSIX path of "
        "(choose file with prompt "
        "\"Select profile\")' "
        "2>/dev/null"
    );
}

std::string chooseSaveProfile()
{
    return runDialog(
        "/usr/bin/osascript -e "
        "'POSIX path of "
        "(choose file name with prompt "
        "\"Save profile\" "
        "default name \"profile.txt\")' "
        "2>/dev/null"
    );
}

// ========================================
// 텍스처 등록
// ========================================

void uploadTexture(
    GLuint& id,
    int w,
    int h,
    const unsigned char* data
)
{
    if (!id)
        glGenTextures(1, &id);

    glBindTexture(GL_TEXTURE_2D, id);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA,
        w,
        h,
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        data
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MIN_FILTER,
        GL_LINEAR
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MAG_FILTER,
        GL_LINEAR
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_S,
        GL_REPEAT
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_T,
        GL_REPEAT
    );
}

// ========================================
// 체크무늬 텍스처
// ========================================

std::vector<unsigned char> checkerPixels()
{
    std::vector<unsigned char> pixels(64*64*4);

    for (int y=0; y<64; y++)
    {
        for (int x=0; x<64; x++)
        {
            int i = (y*64+x)*4;

            unsigned char c =
                ((x/8+y/8)%2) ? 255 : 65;

            pixels[i] = c;
            pixels[i+1] = c;
            pixels[i+2] = c;
            pixels[i+3] = 255;
        }
    }

    return pixels;
}

void makeChecker()
{
    auto p = checkerPixels();

    uploadTexture(
        checker, 64, 64, p.data()
    );
}

// ========================================
// 외부 이미지 불러오기
// ========================================

bool loadTextureFile(const std::string& path)
{
    CFURLRef url =
        CFURLCreateFromFileSystemRepresentation(
            kCFAllocatorDefault,
            (const UInt8*)path.data(),
            path.size(),
            false
        );

    if (!url)
        return false;

    CGImageSourceRef source =
        CGImageSourceCreateWithURL(
            url, nullptr
        );

    CFRelease(url);

    if (!source)
        return false;

    CGImageRef image =
        CGImageSourceCreateImageAtIndex(
            source, 0, nullptr
        );

    CFRelease(source);

    if (!image)
        return false;

    size_t ow = CGImageGetWidth(image);
    size_t oh = CGImageGetHeight(image);

    GLint limit = 0;

    glGetIntegerv(
        GL_MAX_TEXTURE_SIZE,
        &limit
    );

    if (!ow || !oh || limit <= 0)
    {
        CGImageRelease(image);
        return false;
    }

    double scale = std::min(
        1.0,
        double(std::min(4096, limit)) /
        double(std::max(ow, oh))
    );

    int w = std::max(1, int(ow*scale));
    int h = std::max(1, int(oh*scale));

    std::vector<unsigned char> pixels(
        size_t(w)*h*4
    );

    CGColorSpaceRef cs =
        CGColorSpaceCreateDeviceRGB();

    CGContextRef ctx =
        CGBitmapContextCreate(
            pixels.data(),
            w, h, 8, w*4,
            cs,
            kCGImageAlphaPremultipliedLast |
            kCGBitmapByteOrder32Big
        );

    CGColorSpaceRelease(cs);

    if (!ctx)
    {
        CGImageRelease(image);
        return false;
    }

    CGContextSetRGBFillColor(
        ctx, 1, 1, 1, 1
    );

    CGContextFillRect(
        ctx,
        CGRectMake(0, 0, w, h)
    );

    CGContextDrawImage(
        ctx,
        CGRectMake(0, 0, w, h),
        image
    );

    CGContextRelease(ctx);
    CGImageRelease(image);

    for (int y=0; y<h/2; y++)
    {
        for (int x=0; x<w*4; x++)
        {
            std::swap(
                pixels[size_t(y)*w*4+x],
                pixels[size_t(h-1-y)*w*4+x]
            );
        }
    }

    uploadTexture(
        external, w, h, pixels.data()
    );

    texturePath = path;
    mode = 2;

    return true;
}

void loadImage()
{
    std::string path = chooseImage();

    if (path.empty())
    {
        status = "Image selection cancelled";
        return;
    }

    status = loadTextureFile(path)
        ? "Texture loaded successfully"
        : "Failed to load texture";
}

// ========================================
// 중복 제어점 제거
// ========================================

bool samePoint(SORPoint a, SORPoint b)
{
    return std::hypot(
        a.x-b.x,
        a.y-b.y
    ) < 0.001f;
}

std::vector<SORPoint> cleanPoints()
{
    std::vector<SORPoint> result;

    for (auto p : points)
    {
        if (result.empty() ||
            !samePoint(result.back(), p))
        {
            result.push_back(p);
        }
    }

    if (closed)
    {
        while (result.size()>2 &&
               samePoint(
                   result.front(),
                   result.back()
               ))
        {
            result.pop_back();
        }
    }

    return result;
}

// ========================================
// Catmull-Rom Spline
// ========================================

float spline(
    float a,
    float b,
    float c,
    float d,
    float t
)
{
    float t2 = t*t;
    float t3 = t2*t;

    return 0.5f *
    (
        2*b +
        (-a+c)*t +
        (2*a-5*b+4*c-d)*t2 +
        (-a+3*b-3*c+d)*t3
    );
}

// ========================================
// 단면 생성
// ========================================

std::vector<SORPoint> profile()
{
    auto control = cleanPoints();

    int n = int(control.size());

    if (n < 3 || !smooth)
        return control;

    std::vector<SORPoint> result;

    bool loop = closed && n >= 3;

    auto at = [&](int i)
    {
        // Close ON일 때만 순환 연결
        if (loop)
            return control[(i+n)%n];

        // Close OFF일 때는 끝점에서 멈춤
        return control[
            std::clamp(i, 0, n-1)
        ];
    };

    int segments = loop ? n : n-1;

    for (int i=0; i<segments; i++)
    {
        auto a = at(i-1);
        auto b = at(i);
        auto c = at(i+1);
        auto d = at(i+2);

        for (int j=0; j<SPLINE_STEPS; j++)
        {
            float t =
                float(j)/SPLINE_STEPS;

            SORPoint p =
            {
                std::max(
                    0.0f,
                    spline(
                        a.x,b.x,c.x,d.x,t
                    )
                ),

                std::max(
                    0.0f,
                    spline(
                        a.y,b.y,c.y,d.y,t
                    )
                )
            };

            if (result.empty() ||
                !samePoint(result.back(),p))
            {
                result.push_back(p);
            }
        }
    }

    if (!loop)
    {
        if (result.empty() ||
            !samePoint(
                result.back(),
                control.back()
            ))
        {
            result.push_back(control.back());
        }
    }

    if (loop &&
        result.size()>2 &&
        samePoint(
            result.front(),
            result.back()
        ))
    {
        result.pop_back();
    }

    return result;
}

// ========================================
// 단면 연결 방향
// ========================================

bool isLoop(const std::vector<SORPoint>& p)
{
    return closed && p.size()>=3;
}

float outwardDirection(
    const std::vector<SORPoint>& p
)
{
    if (p.size()<2)
        return 1.0f;

    if (!isLoop(p))
    {
        return p.back().y >= p.front().y
            ? 1.0f : -1.0f;
    }

    double area = 0;

    int n = int(p.size());

    for (int i=0; i<n; i++)
    {
        int next = (i+1)%n;

        area +=
            double(p[i].x)*p[next].y -
            double(p[next].x)*p[i].y;
    }

    return area<0 ? -1.0f : 1.0f;
}

// ========================================
// 모델 위아래 반전
// ========================================

float flipCenter = 0;

void updateFlipCenter(
    const std::vector<SORPoint>& p
)
{
    if (p.empty())
    {
        flipCenter = 0;
        return;
    }

    float minY = p.front().y;
    float maxY = p.front().y;

    for (const auto& q : p)
    {
        minY = std::min(minY,q.y);
        maxY = std::max(maxY,q.y);
    }

    flipCenter = (minY+maxY)*0.5f;
}

// ========================================
// SOR 정점 계산
// ========================================

Vec3 position(SORPoint p, float u)
{
    float a = 2*PI*u;

    float y = p.y;

    if (flipModel)
        y = 2*flipCenter-y;

    return
    {
        p.x*0.02f*std::cos(a),
        y*0.02f,
        p.x*0.02f*std::sin(a)
    };
}

// ========================================
// 법선 계산
// ========================================

Vec3 calculateNormal(
    const std::vector<SORPoint>& p,
    int i,
    float u,
    float direction
)
{
    int n = int(p.size());

    if (n<2)
        return {0,1,0};

    int prev;
    int next;

    if (isLoop(p))
    {
        prev = (i-1+n)%n;
        next = (i+1)%n;
    }
    else
    {
        prev = std::max(0,i-1);
        next = std::min(n-1,i+1);
    }

    float dr = p[next].x-p[prev].x;
    float dy = p[next].y-p[prev].y;

    float len = std::hypot(dr,dy);

    if (len<0.000001f)
        return {0,flipModel ? -1.0f : 1.0f,0};

    float nr = direction*dy/len;
    float ny = direction*(-dr)/len;

    if (flipModel)
        ny = -ny;

    float a = 2*PI*u;

    return
    {
        nr*std::cos(a),
        ny,
        nr*std::sin(a)
    };
}

// ========================================
// UV 좌표
// ========================================

SORPoint calculateUV(float u,float v)
{
    for (int i=0; i<uvRotation; i++)
    {
        float old = u;

        u = 1-v;
        v = old;
    }

    if (flipUV)
        v = 1.0f-v;

    return {u*repeat,v};
}

std::vector<float> profileUV(
    const std::vector<SORPoint>& p
)
{
    int n = int(p.size());

    if (n == 0)
        return {};

    bool loop = isLoop(p);

    std::vector<float> v(
        n+(loop ? 1 : 0),
        0
    );

    for (int i=1; i<int(v.size()); i++)
    {
        int a = (i-1)%n;
        int b = i%n;

        v[i] = v[i-1] +
            std::hypot(
                p[b].x-p[a].x,
                p[b].y-p[a].y
            );
    }

    if (!v.empty() && v.back()>0)
    {
        float total = v.back();

        for (auto& value : v)
            value /= total;
    }

    return v;
}

// ========================================
// 2D 격자
// ========================================

void drawGrid()
{
    glColor3f(0.23f,0.24f,0.27f);

    glBegin(GL_LINES);

    for (float x=axis(); x<W/2; x+=25)
    {
        glVertex2f(x,0);
        glVertex2f(x,editorHeight());
    }

    for (float x=axis()-25; x>=0; x-=25)
    {
        glVertex2f(x,0);
        glVertex2f(x,editorHeight());
    }

    for (float y=floorY();
         y<editorHeight(); y+=25)
    {
        glVertex2f(0,y);
        glVertex2f(W/2,y);
    }

    for (float y=floorY()-25; y>=0; y-=25)
    {
        glVertex2f(0,y);
        glVertex2f(W/2,y);
    }

    glEnd();

    glBegin(GL_LINES);

    glColor3f(0.3f,0.8f,0.4f);

    glVertex2f(axis(),0);
    glVertex2f(axis(),editorHeight());

    glColor3f(0.9f,0.3f,0.3f);

    glVertex2f(0,floorY());
    glVertex2f(W/2,floorY());

    glEnd();
}

// ========================================
// 2D 단면 표시
// ========================================

void drawProfile()
{
    auto p = profile();

    glColor3f(0.3f,0.65f,1);

    glLineWidth(2);

    // 열린 곡선은 마지막 점에서 끝남
    // 닫힌 곡선은 첫 번째 점까지 연결

    if (closed && p.size()>=3)
        glBegin(GL_LINE_LOOP);
    else
        glBegin(GL_LINE_STRIP);

    for (auto q : p)
    {
        glVertex2f(
            axis()+q.x,
            floorY()+q.y
        );
    }

    glEnd();

    glLineWidth(1);
    glPointSize(9);

    glBegin(GL_POINTS);

    for (int i=0; i<int(points.size()); i++)
    {
        glColor3f(
            1,
            i==selected ? 1 : 0.5f,
            0.2f
        );

        glVertex2f(
            axis()+points[i].x,
            floorY()+points[i].y
        );
    }

    glEnd();
}

// ========================================
// 3D 바닥
// ========================================

void drawFloor()
{
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);

    glColor3f(0.35f,0.37f,0.42f);

    glBegin(GL_LINES);

    for (int i=-10; i<=10; i++)
    {
        glVertex3f(i,0,-10);
        glVertex3f(i,0,10);

        glVertex3f(-10,0,i);
        glVertex3f(10,0,i);
    }

    glColor3f(0.3f,0.8f,0.4f);

    glVertex3f(0,0,0);
    glVertex3f(0,14,0);

    glEnd();
}

// ========================================
// 조명
// ========================================

void setupLighting()
{
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);
    glEnable(GL_NORMALIZE);

    glShadeModel(GL_SMOOTH);

    GLfloat ambient[] =
    {
        0.8f,0.8f,0.8f,1
    };

    GLfloat diffuse[] =
    {
        0.2f,0.2f,0.2f,1
    };

    GLfloat keyPosition[] =
    {
        4,7,8,0
    };

    GLfloat fillPosition[] =
    {
        -4,-7,-8,0
    };

    GLfloat zero[] =
    {
        0,0,0,1
    };

    glLightModelfv(
        GL_LIGHT_MODEL_AMBIENT,
        ambient
    );

    glLightModeli(
        GL_LIGHT_MODEL_TWO_SIDE,
        GL_FALSE
    );

    glLightfv(
        GL_LIGHT0,
        GL_AMBIENT,
        zero
    );

    glLightfv(
        GL_LIGHT1,
        GL_AMBIENT,
        zero
    );

    glLightfv(
        GL_LIGHT0,
        GL_DIFFUSE,
        diffuse
    );

    glLightfv(
        GL_LIGHT1,
        GL_DIFFUSE,
        diffuse
    );

    glPushMatrix();
    glLoadIdentity();

    glLightfv(
        GL_LIGHT0,
        GL_POSITION,
        keyPosition
    );

    glLightfv(
        GL_LIGHT1,
        GL_POSITION,
        fillPosition
    );

    glPopMatrix();

    glLightfv(
        GL_LIGHT0,
        GL_SPECULAR,
        zero
    );

    glLightfv(
        GL_LIGHT1,
        GL_SPECULAR,
        zero
    );

    glEnable(GL_COLOR_MATERIAL);

    glColorMaterial(
        GL_FRONT_AND_BACK,
        GL_AMBIENT_AND_DIFFUSE
    );

    glMaterialfv(
        GL_FRONT_AND_BACK,
        GL_SPECULAR,
        zero
    );
}

// ========================================
// SOR 정점 출력
// ========================================

void emitVertex(
    const std::vector<SORPoint>& p,
    int i,
    float u,
    float v,
    float direction
)
{
    auto N = calculateNormal(
        p,i,u,direction
    );

    glNormal3f(N.x,N.y,N.z);

    auto uv = calculateUV(u,v);

    glTexCoord2f(uv.x,uv.y);

    auto pos = position(p[i],u);

    glVertex3f(
        pos.x,pos.y,pos.z
    );
}

// ========================================
// SOR 모델 출력
// ========================================

void drawSOR()
{
    auto p = profile();

    int n = int(p.size());

    if (n<2)
        return;

    updateFlipCenter(p);

    bool loop = isLoop(p);

    // Close OFF에서는 마지막 점과
    // 첫 번째 점 사이에 면을 만들지 않음

    int segments = loop ? n : n-1;

    float direction = outwardDirection(p);

    auto v = profileUV(p);

    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glDisable(GL_FOG);

    glPolygonMode(
        GL_FRONT_AND_BACK,
        wire ? GL_LINE : GL_FILL
    );

    if (!wire && lighting)
    {
        setupLighting();
    }
    else
    {
        glDisable(GL_LIGHTING);
        glDisable(GL_LIGHT0);
        glDisable(GL_LIGHT1);
        glDisable(GL_COLOR_MATERIAL);
    }

    if (mode && !wire)
    {
        glEnable(GL_TEXTURE_2D);

        glBindTexture(
            GL_TEXTURE_2D,
            mode==1 ? checker : external
        );

        glTexEnvi(
            GL_TEXTURE_ENV,
            GL_TEXTURE_ENV_MODE,
            lighting ? GL_MODULATE : GL_REPLACE
        );
    }
    else
    {
        glDisable(GL_TEXTURE_2D);
    }

    if (mode && !wire)
        glColor3f(1,1,1);
    else
        glColor3fv(colors[color]);

    glBegin(GL_TRIANGLES);

    for (int i=0; i<segments; i++)
    {
        int next = (i+1)%n;

        for (int j=0; j<slices; j++)
        {
            float u = float(j)/slices;
            float U = float(j+1)/slices;

            auto A = [&]()
            {
                emitVertex(
                    p,i,u,v[i],direction
                );
            };

            auto B = [&]()
            {
                emitVertex(
                    p,i,U,v[i],direction
                );
            };

            auto C = [&]()
            {
                emitVertex(
                    p,next,U,v[i+1],direction
                );
            };

            auto D = [&]()
            {
                emitVertex(
                    p,next,u,v[i+1],direction
                );
            };

            if ((direction>0) != flipModel)
            {
                if (p[i].x>0.00001f)
                {
                    A(); C(); B();
                }

                if (p[next].x>0.00001f)
                {
                    A(); D(); C();
                }
            }
            else
            {
                if (p[i].x>0.00001f)
                {
                    A(); B(); C();
                }

                if (p[next].x>0.00001f)
                {
                    A(); C(); D();
                }
            }
        }
    }

    glEnd();

    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glDisable(GL_COLOR_MATERIAL);

    glPolygonMode(
        GL_FRONT_AND_BACK,
        GL_FILL
    );
}

// ========================================
// 체크무늬 BMP 저장
// ========================================

bool saveCheckerBMP(const fs::path& path)
{
    auto p = checkerPixels();

    std::ofstream out(
        path,std::ios::binary
    );

    if (!out)
        return false;

    auto write16 = [&](unsigned int v)
    {
        out.put(char(v&255));
        out.put(char((v>>8)&255));
    };

    auto write32 = [&](unsigned int v)
    {
        for (int i=0; i<4; i++)
            out.put(char((v>>(8*i))&255));
    };

    out.put('B');
    out.put('M');

    write32(54+64*64*3);
    write16(0);
    write16(0);
    write32(54);

    write32(40);
    write32(64);
    write32(64);

    write16(1);
    write16(24);

    write32(0);
    write32(64*64*3);

    write32(2835);
    write32(2835);
    write32(0);
    write32(0);

    for (int y=0; y<64; y++)
    {
        for (int x=0; x<64; x++)
        {
            int i = (y*64+x)*4;

            out.put(char(p[i+2]));
            out.put(char(p[i+1]));
            out.put(char(p[i]));
        }
    }

    out.close();

    return bool(out);
}

// ========================================
// OBJ 내보내기
// ========================================

void exportOBJ()
{
    auto p = profile();

    int n = int(p.size());

    if (n<2)
    {
        status = "Create a model first";
        return;
    }

    updateFlipCenter(p);

    std::string folder = chooseFolder();

    if (folder.empty())
    {
        status = "Export cancelled";
        return;
    }

    try
    {
        fs::path dir =
            fs::path(folder)/"SOR_Model";

        int count = 1;

        while (fs::exists(dir))
        {
            dir = fs::path(folder)/
                ("SOR_Model_"+
                 std::to_string(count++));
        }

        if (mode==2 && !fs::exists(texturePath))
        {
            status = "Original texture missing";
            return;
        }

        fs::create_directories(dir);

        std::string texName;

        if (mode==2)
        {
            fs::path source(texturePath);

            texName = "texture" +
                source.extension().string();

            fs::copy_file(
                source,
                dir/texName
            );
        }

        if (mode==1)
        {
            texName = "checker.bmp";

            if (!saveCheckerBMP(dir/texName))
            {
                status = "Texture export failed";
                return;
            }
        }

        std::ofstream obj(dir/"model.obj");
        std::ofstream mtl(dir/"model.mtl");

        if (!obj || !mtl)
        {
            status = "Cannot create export files";
            return;
        }

        obj.imbue(std::locale::classic());
        mtl.imbue(std::locale::classic());

        obj << std::fixed
            << std::setprecision(7);

        obj << "# SOR Model\n";
        obj << "mtllib model.mtl\n";
        obj << "o SOR_Model\n";

        bool loop = isLoop(p);

        int segments = loop ? n : n-1;

        float direction =
            outwardDirection(p);

        auto v = profileUV(p);

        std::vector<std::vector<int>> ids(
            n,
            std::vector<int>(slices)
        );

        int vertexCount = 0;

        for (int i=0; i<n; i++)
        {
            bool pole = p[i].x<0.00001f;

            int count = pole ? 1 : slices;

            for (int j=0; j<count; j++)
            {
                auto pos = position(
                    p[i],
                    float(j)/slices
                );

                obj << "v "
                    << pos.x << " "
                    << pos.y << " "
                    << pos.z << "\n";

                ids[i][j] = ++vertexCount;
            }

            if (pole)
            {
                for (int j=1; j<slices; j++)
                    ids[i][j] = ids[i][0];
            }
        }

        int uvRows = n+(loop ? 1 : 0);

        for (int i=0; i<uvRows; i++)
        {
            for (int j=0; j<=slices; j++)
            {
                auto uv = calculateUV(
                    float(j)/slices,
                    v[i]
                );

                obj << "vt "
                    << uv.x << " "
                    << uv.y << "\n";
            }
        }

        for (int i=0; i<n; i++)
        {
            for (int j=0; j<slices; j++)
            {
                auto N = calculateNormal(
                    p,i,
                    float(j)/slices,
                    direction
                );

                obj << "vn "
                    << N.x << " "
                    << N.y << " "
                    << N.z << "\n";
            }
        }

        obj << "usemtl SOR_Material\n";
        obj << "s 1\n";

        auto ref = [&](int i,int j)
        {
            int ri = i%n;
            int rj = j%slices;

            int vi = ids[ri][rj];

            int ti =
                i*(slices+1)+j+1;

            int ni =
                ri*slices+rj+1;

            return
                std::to_string(vi)+"/"+
                std::to_string(ti)+"/"+
                std::to_string(ni);
        };

        auto triangle = [&](
            std::string a,
            std::string b,
            std::string c
        )
        {
            if ((direction<0) != flipModel)
                std::swap(b,c);

            obj << "f "
                << a << " "
                << b << " "
                << c << "\n";
        };

        for (int i=0; i<segments; i++)
        {
            int next = (i+1)%n;

            for (int j=0; j<slices; j++)
            {
                auto a = ref(i,j);
                auto b = ref(i,j+1);
                auto c = ref(i+1,j+1);
                auto d = ref(i+1,j);

                if (p[i].x>0.00001f)
                    triangle(a,c,b);

                if (p[next].x>0.00001f)
                    triangle(a,d,c);
            }
        }

        mtl << "newmtl SOR_Material\n";
        mtl << "Ka 1.0 1.0 1.0\n";

        if (mode)
        {
            mtl << "Kd 1.0 1.0 1.0\n";
        }
        else
        {
            mtl << "Kd "
                << colors[color][0] << " "
                << colors[color][1] << " "
                << colors[color][2] << "\n";
        }

        mtl << "Ks 0.0 0.0 0.0\n";
        mtl << "Ns 0\n";
        mtl << "d 1.0\n";

        mtl << "illum "
            << (lighting ? 1 : 0)
            << "\n";

        if (!texName.empty())
        {
            mtl << "map_Kd "
                << texName << "\n";
        }

        obj.close();
        mtl.close();

        if (!obj || !mtl)
        {
            status = "Export write failed";
            return;
        }

        status = "OBJ export successful";

        printf(
            "\nExport completed:\n%s\n",
            dir.string().c_str()
        );
    }
    catch (const std::exception& e)
    {
        status = "Export failed";

        printf("%s\n",e.what());
    }
}

// ========================================
// Profile 저장
// ========================================

void saveProfile()
{
    if (points.empty())
    {
        status = "No profile to save";
        return;
    }

    std::string path = chooseSaveProfile();

    if (path.empty())
    {
        status = "Save cancelled";
        return;
    }

    if (fs::path(path).extension()!=".txt")
        path += ".txt";

    std::ofstream out(path);

    if (!out)
    {
        status = "Cannot save profile";
        return;
    }

    out.imbue(std::locale::classic());

    out << "SOR_PROFILE_V2\n";

    out << slices << " "
        << color << " "
        << smooth << " "
        << closed << " "
        << mode << " "
        << repeat << " "
        << uvRotation << "\n";

    out << flipModel << " "
        << flipUV << " "
        << lighting << "\n";

    out << std::quoted(texturePath) << "\n";

    out << points.size() << "\n";

    out << std::setprecision(9);

    for (auto p : points)
    {
        out << p.x << " "
            << p.y << "\n";
    }

    out.close();

    status = out
        ? "Profile saved successfully"
        : "Profile save failed";
}

// ========================================
// Profile 불러오기
// ========================================

void loadProfile()
{
    std::string path = chooseProfile();

    if (path.empty())
    {
        status = "Load cancelled";
        return;
    }

    std::ifstream in(path);

    in.imbue(std::locale::classic());

    std::string header;

    if (!(in>>header) ||
        (header!="SOR_PROFILE_V1" &&
         header!="SOR_PROFILE_V2"))
    {
        status = "Invalid profile file";
        return;
    }

    int s,c,sm,cl,m,r,uv;

    int fm = 0;
    int fu = 0;
    int li = 0;

    std::string tex;

    size_t n;

    if (!(in>>s>>c>>sm>>cl>>m>>r>>uv))
    {
        status = "Invalid profile data";
        return;
    }

    if (header=="SOR_PROFILE_V2")
    {
        if (!(in>>fm>>fu>>li))
        {
            status = "Invalid settings";
            return;
        }
    }

    if (!(in>>std::quoted(tex)) ||
        !(in>>n) ||
        n>10000)
    {
        status = "Invalid profile data";
        return;
    }

    std::vector<SORPoint> loaded(n);

    for (auto& p : loaded)
    {
        if (!(in>>p.x>>p.y) ||
            !std::isfinite(p.x) ||
            !std::isfinite(p.y) ||
            p.x<0 || p.y<0)
        {
            status = "Invalid point data";
            return;
        }
    }

    points = loaded;

    slices = std::clamp(s,6,360);
    color = std::clamp(c,0,6);

    smooth = sm!=0;
    closed = cl!=0;

    flipModel = fm!=0;
    flipUV = fu!=0;
    lighting = li!=0;

    points = cleanPoints();

    repeat = std::clamp(r,1,20);
    uvRotation = std::clamp(uv,0,3);

    selected = -1;

    mode = 0;
    texturePath.clear();

    if (m==1)
        mode = 1;

    if (m==2)
    {
        if (!loadTextureFile(tex))
        {
            status =
                "Profile loaded; texture missing";

            return;
        }
    }

    status = "Profile loaded successfully";
}

// ========================================
// 새로운 모델
// ========================================

void newModel()
{
    points.clear();

    selected = -1;
    slices = 180;
    color = 0;

    mode = 0;
    repeat = 1;
    uvRotation = 0;

    smooth = true;

    // 새 모델도 항상 열린 곡선
    closed = false;

    wire = false;
    rotating = false;

    flipModel = false;
    flipUV = false;
    lighting = false;

    rx = 15;
    ry = 35;
    zoom = 32;

    texturePath.clear();

    status = "New model - Open Profile";
}

// ========================================
// UI 버튼
// ========================================

void button(
    float x,
    float y,
    float w,
    const char* s,
    int id,
    bool active=false
)
{
    buttons.push_back(
        {x,y,w,28,id}
    );

    glColor3f(
        active ? 0.25f : 0.30f,
        active ? 0.45f : 0.32f,
        active ? 0.72f : 0.37f
    );

    rect(x,y,w,28);

    int len = 0;

    for (auto p=s; *p; p++)
    {
        len += glutBitmapWidth(
            GLUT_BITMAP_HELVETICA_12,
            *p
        );
    }

    glColor3f(1,1,1);

    text(
        x+(w-len)/2,
        y+10,
        s
    );
}

// ========================================
// 하단 도구 모음
// ========================================


void inputCoordinates()
{
    std::string raw = runDialog(
        "/usr/bin/osascript -e "
        "'text returned of (display dialog "
        "\"Enter X,Y coordinates. Separate points with semicolons.\" "
        "default answer \"0,0; 50,13.4; 100,100; 0,200\" "
        "buttons {\"Cancel\", \"Apply\"} "
        "default button \"Apply\")' "
        "2>/dev/null"
    );

    if (raw.empty())
    {
        status = "Coordinate input cancelled";
        return;
    }

    for (char& c : raw)
    {
        if (c == ',')
            c = ' ';

        if (c == ';' || c == '\r')
            c = '\n';
    }

    std::istringstream input(raw);
    input.imbue(std::locale::classic());

    std::vector<SORPoint> imported;

    std::string line;

    while (std::getline(input, line))
    {
        std::istringstream row(line);
        row.imbue(std::locale::classic());

        row >> std::ws;

        if (row.eof())
            continue;

        float x, y;

        if (!(row >> x >> y) ||
            !std::isfinite(x) ||
            !std::isfinite(y) ||
            x < 0 || y < 0)
        {
            status = "Invalid coordinates";
            return;
        }

        row >> std::ws;

        if (!row.eof())
        {
            status = "Use one X,Y pair per line";
            return;
        }

        imported.push_back({x, y});

        if (imported.size() > 1000)
        {
            status = "Too many points";
            return;
        }
    }

    if (imported.empty())
    {
        status = "No coordinates entered";
        return;
    }

    points = imported;
    selected = -1;
    closed = false;

    status = std::to_string(points.size()) +
             " coordinates imported";

    glutPostRedisplay();
}

void toolbar()

{
    buttons.clear();

    glColor3f(0.16f,0.17f,0.20f);

    rect(0,0,W,BAR);

    for (int i=0; i<7; i++)
    {
        float x = 10+i*30;

        glColor3fv(colors[i]);

        rect(x,115,24,24);

        buttons.push_back(
            {x,115,24,24,i}
        );

        if (color==i)
        {
            glColor3f(1,1,1);

            glBegin(GL_LINE_LOOP);

            glVertex2f(x,115);
            glVertex2f(x+24,115);
            glVertex2f(x+24,139);
            glVertex2f(x,139);

            glEnd();
        }
    }

    button(230,115,95,
        "Load Image",10,mode==2);

    button(330,115,75,
        "Checker",11,mode==1);

    button(410,115,90,
        "No Texture",12,mode==0);

    button(505,115,70,
        "Wire",13,wire);

    button(580,115,75,
        "Smooth",14,smooth);

    // 현재 Close 상태를 명확하게 표시

    button(660,115,95,
        closed ? "Close ON" : "Close OFF",
        15,closed);

    button(760,115,75,
        "Repeat -",16);

    button(840,115,75,
        "Repeat +",17);

    button(920,115,85,
        "Rotate UV",18);

    button(10,75,35,"-",19);
    button(50,75,35,"+",20);

    char s[128];

    snprintf(
        s,sizeof(s),
        "Slices: %d",slices
    );

    glColor3f(1,1,1);

    text(95,85,s);

    button(190,75,65,"Undo",21);
    button(260,75,65,"Clear",22);

    button(330,75,75,"Zoom +",23);
    button(410,75,75,"Zoom -",24);

    button(490,75,90,"Reset View",25);

    snprintf(
        s,sizeof(s),
        "Repeat: %d   UV: %d deg",
        repeat,uvRotation*90
    );

    glColor3f(1,1,1);

    text(595,85,s);

    button(10,35,120,
        "Export OBJ",26,true);

    button(140,35,120,
        "Save Profile",27);

    button(270,35,120,
        "Load Profile",28);

    button(400,35,120,
        "New Model",29);

    button(530,35,100,
        "Flip Model",30,flipModel);

    button(640,35,100,
        "Flip UV",31,flipUV);

    button(750,35,120,
        lighting ? "Lighting ON" : "Lighting OFF",
        32,lighting);

    snprintf(
        s,sizeof(s),
        "Control points: %zu",
        points.size()
    );

    glColor3f(1,1,1);

    text(885,45,s);

    button(1030,115,160,
        "Input Coordinates",33);


    glColor3f(0.5f,0.9f,0.65f);

    text(10,12,status.c_str());
}

// ========================================
// 버튼 동작
// ========================================

void action(int id)
{
    if (id>=0 && id<7)
        color = id;

    switch (id)
    {
        case 10:
            loadImage();
            break;

        case 11:
            mode = 1;
            break;

        case 12:
            mode = 0;
            break;

        case 13:
            wire = !wire;
            break;

        case 14:
            smooth = !smooth;
            break;

        case 15:

            closed = !closed;

            selected = -1;

            status = closed
                ? "Closed Profile - ON"
                : "Open Profile - OFF";

            break;

        case 16:
            repeat = std::max(1,repeat-1);
            break;

        case 17:
            repeat = std::min(20,repeat+1);
            break;

        case 18:
            uvRotation = (uvRotation+1)%4;
            break;

        case 19:
            slices = std::max(6,slices-6);
            break;

        case 20:
            slices = std::min(360,slices+6);
            break;

        case 21:
            if (!points.empty())
                points.pop_back();

            selected = -1;
            break;

        case 22:
            points.clear();
            selected = -1;
            closed = false;

            status = "Points cleared - Open Profile";
            break;

        case 23:
            zoom -= 2;
            break;

        case 24:
            zoom += 2;
            break;

        case 25:
            rx = 15;
            ry = 35;
            zoom = 32;
            break;

        case 26:
            exportOBJ();
            break;

        case 27:
            saveProfile();
            break;

        case 28:
            loadProfile();
            break;

        case 29:
            newModel();
            break;

        case 30:
            flipModel = !flipModel;

            status = flipModel
                ? "Model flipped"
                : "Model restored";
            break;

        case 31:
            flipUV = !flipUV;

            status = flipUV
                ? "Texture flipped"
                : "Texture restored";
            break;

        case 33:
            inputCoordinates();
            break;

        case 32:
            lighting = !lighting;

            status = lighting
                ? "Lighting enabled"
                : "Lighting disabled";
            break;
    }

    zoom = std::clamp(
        zoom,5.0f,80.0f
    );

    glutPostRedisplay();
}

// ========================================
// 점 선택
// ========================================

int findPoint(float x,float y)
{
    int index = -1;

    // 가까운 점도 따로 찍을 수 있도록
    // 선택 반경을 줄임

    float best = 4;

    for (int i=0; i<int(points.size()); i++)
    {
        float d = std::hypot(
            points[i].x-x,
            points[i].y-y
        );

        if (d<=best)
        {
            best = d;
            index = i;
        }
    }

    return index;
}

// ========================================
// 세밀한 점 입력
// ========================================

SORPoint snap(float x,float y)
{
    const float step = 5.0f;

    return
    {
        std::round(
            std::max(0.0f,x)/step
        )*step,

        std::round(
            std::max(0.0f,y)/step
        )*step
    };
}

// ========================================
// 마우스 클릭
// ========================================

void mouse(
    int b,
    int state,
    int x,
    int y
)
{
    if (state==GLUT_UP)
    {
        selected = -1;
        rotating = false;

        glutPostRedisplay();
        return;
    }

    float sy = H-y;

    if (sy<BAR)
    {
        if (b==GLUT_LEFT_BUTTON)
        {
            for (auto t : buttons)
            {
                if (x>=t.x &&
                    x<=t.x+t.w &&
                    sy>=t.y &&
                    sy<=t.y+t.h)
                {
                    action(t.id);
                    return;
                }
            }
        }

        return;
    }

    if (x>=W/2)
    {
        if (b==GLUT_LEFT_BUTTON)
        {
            rotating = true;

            mx = x;
            my = y;
        }

        if (b==3)
            action(23);

        if (b==4)
            action(24);

        return;
    }

    float px = x-axis();
    float py = sy-BAR-floorY();

    int i = findPoint(px,py);

    if (b==GLUT_LEFT_BUTTON)
    {
        if (i>=0)
        {
            selected = i;
        }
        else if (px>=0 && py>=0)
        {
            auto q = snap(px,py);

            int existing =
                findPoint(q.x,q.y);

            if (existing>=0)
            {
                selected = existing;
            }
            else
            {
                points.push_back(q);

                selected =
                    int(points.size())-1;

                char info[128];

                snprintf(
                    info,sizeof(info),
                    "Point %zu : X %.0f, Y %.0f",
                    points.size(),
                    q.x,q.y
                );

                status = info;
            }
        }
    }

    if (b==GLUT_RIGHT_BUTTON && i>=0)
    {
        points.erase(
            points.begin()+i
        );

        selected = -1;

        status = "Point deleted";
    }

    glutPostRedisplay();
}

// ========================================
// 마우스 드래그
// ========================================

void motion(int x,int y)
{
    if (rotating)
    {
        ry += (x-mx)*0.5f;

        rx = std::clamp(
            rx+(y-my)*0.5f,
            -180.0f,
            180.0f
        );

        mx = x;
        my = y;
    }
    else if (
        selected>=0 &&
        selected<int(points.size()) &&
        x<W/2
    )
    {
        points[selected] = snap(
            x-axis(),
            H-y-BAR-floorY()
        );
    }

    glutPostRedisplay();
}

// ========================================
// 키보드
// ========================================

void keyboard(unsigned char k,int,int)
{
    switch (k)
    {
        case 'i':
        case 'I':
            action(33);
            break;

        case 'x':
        case 'X':
            action(22);
            break;

        case 'z':
        case 'Z':
            action(21);
            break;

        case '+':
        case '=':
            action(23);
            break;

        case '-':
            action(24);
            break;

        case 'r':
        case 'R':
            action(25);
            break;

        case 'e':
        case 'E':
            action(26);
            break;

        case 's':
        case 'S':
            action(27);
            break;

        case 'l':
        case 'L':
            action(28);
            break;

        case 'f':
        case 'F':
            action(30);
            break;

        case 'u':
        case 'U':
            action(31);
            break;

        case 'h':
        case 'H':
            action(32);
            break;

        // C 키로 Close ON/OFF 전환

        case 'c':
        case 'C':
            action(15);
            break;
    }
}

// ========================================
// 전체 화면
// ========================================

void display()
{
    glClearColor(
        0.18f,0.19f,0.22f,1
    );

    glClear(
        GL_COLOR_BUFFER_BIT |
        GL_DEPTH_BUFFER_BIT
    );

    int half = W/2;
    int h = editorHeight();

    // 왼쪽 2D 화면

    glViewport(0,BAR,half,h);

    setup2D(half,h);

    glColor3f(0.1f,0.11f,0.13f);

    rect(0,0,half,h);

    drawGrid();
    drawProfile();

    glColor3f(1,1,1);

    text(
        15,h-25,
        "2D PROFILE EDITOR"
    );

    text(
        15,h-45,
        "Click: Add / Drag: Move / Right-click: Delete"
    );

    if (closed)
    {
        glColor3f(1.0f,0.7f,0.3f);

        text(
            15,h-65,
            "CLOSED PROFILE"
        );
    }
    else
    {
        glColor3f(0.4f,1.0f,0.6f);

        text(
            15,h-65,
            "OPEN PROFILE"
        );
    }

    // 오른쪽 3D 화면

    glViewport(
        half,BAR,W-half,h
    );

    glEnable(GL_DEPTH_TEST);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    gluPerspective(
        45.0,
        double(W-half)/h,
        0.1,
        200
    );

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glTranslatef(
        0,
        -4.0f,
        -zoom
    );

    glRotatef(rx,1,0,0);
    glRotatef(ry,0,1,0);

    drawFloor();
    drawSOR();

    // 오른쪽 화면 제목

    setup2D(W-half,h);

    glColor3f(1,1,1);

    text(
        15,h-25,
        "3D SOR PREVIEW"
    );

    text(
        15,h-45,
        "Drag to rotate"
    );

    // 하단 UI

    glViewport(0,0,W,H);

    setup2D(W,H);

    toolbar();

    glutSwapBuffers();
}

// ========================================
// 화면 크기 변경
// ========================================

void reshape(int w,int h)
{
    W = std::max(2,w);
    H = std::max(BAR+1,h);

    glutPostRedisplay();
}

// ========================================
// MAIN
// ========================================

int main(int argc,char** argv)
{
    glutInit(&argc,argv);

    glutInitDisplayMode(
        GLUT_DOUBLE |
        GLUT_RGBA |
        GLUT_DEPTH
    );

    glutInitWindowSize(W,H);

    glutInitWindowPosition(100,100);

    glutCreateWindow(
        "SOR Modeller - Open Profile"
    );

    glEnable(GL_DEPTH_TEST);

    glShadeModel(GL_SMOOTH);

    makeChecker();

    // 시작 시 열린 곡선 설정

    closed = false;

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    glutKeyboardFunc(keyboard);

    glutMainLoop();

    return 0;
}