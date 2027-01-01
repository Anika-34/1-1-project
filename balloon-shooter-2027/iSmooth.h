// iSmooth.h: a few extra functions in the style of iGraphics.
//
// iGraphics.h itself is not changed. Include this after it. As in iGraphics,
// (x, y) is the bottom left corner and y goes up.
//
//   iSmoothSetup()                    call once, at the start of the first iDraw()
//   iLoadPicture("a.png")             loads a PNG, JPG or BMP once and returns its number
//   iPicture(number, x, y, w, h)      draws it at any size, with smooth see-through edges
//   iSetColorA(r, g, b, a)            iSetColor with see-through: a is 0 (invisible) to 1 (solid)
//   iRoundBox(x, y, w, h, radius)     iFilledRectangle with round corners
//   iSmoothCircle(x, y, r)            iFilledCircle with smooth edges
//   iSmoothRing(x, y, r, thickness)   iCircle with smooth edges
//   iLoadFont("font")                 loads font.png and font.txt and returns the font's number
//   iFancyText(font, x, y, size, text, align)     iText with a real font. align: -1 left, 0 centre, 1 right
#pragma once

static void iSmoothSetup()
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
}

static void iSetColorA(double r, double g, double b, double a)
{
    if(a < 0) a = 0;
    if(a > 1) a = 1;
    glColor4f(r / 255 * a, g / 255 * a, b / 255 * a, a);
}

// Gives the picture to the graphics card, which keeps it. iShowBMP reads the file again on every frame.
static int iMakePicture(unsigned char *data, int width, int height)
{
    for(int i = 0; i < width * height; i++)
    {
        unsigned char *p = data + i * 4;
        for(int k = 0; k < 3; k++) p[k] = p[k] * p[3] / 255;
    }
    GLuint number;
    glGenTextures(1, &number);
    glBindTexture(GL_TEXTURE_2D, number);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, 0x812F);               // clamp to edge
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, 0x812F);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameterf(GL_TEXTURE_2D, 0x8501 /* LOD bias */, -0.5f);
    glTexParameteri(GL_TEXTURE_2D, 0x8191 /* make smaller copies */, GL_TRUE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    return number;
}

static int iLoadPicture(const char *filename)
{
    int width, height, n;
    stbi_set_flip_vertically_on_load(1);
    unsigned char *data = stbi_load(filename, &width, &height, &n, 4);
    if(!data)
    {
        char message[300];
        sprintf(message, "Could not open %.200s.\nKeep the assets folder next to the game.", filename);
        MessageBoxA(0, message, "Missing picture", MB_ICONERROR);
        exit(1);
    }
    int number = iMakePicture(data, width, height);
    stbi_image_free(data);
    return number;
}

// Draws the part of a picture from (u1, v1) to (u2, v2), where 0 is one edge and 1 is the other.
static void iPicturePart(int number, double x, double y, double w, double h, double u1, double v1, double u2, double v2)
{
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, number);
    glBegin(GL_QUADS);
    glTexCoord2f(u1, v1); glVertex2f(x, y);
    glTexCoord2f(u2, v1); glVertex2f(x + w, y);
    glTexCoord2f(u2, v2); glVertex2f(x + w, y + h);
    glTexCoord2f(u1, v2); glVertex2f(x, y + h);
    glEnd();
    glDisable(GL_TEXTURE_2D);
}

static void iPicture(int number, double x, double y, double w, double h)
{
    iSetColorA(255, 255, 255, 1);
    iPicturePart(number, x, y, w, h, 0, 0, 1, 1);
}

// A white circle with soft edges. Circles and round corners are cut from it.
static int iDisc()
{
    static int number = 0;
    if(number) return number;
    const int size = 256;
    unsigned char *data = new unsigned char[size * size * 4];
    for(int i = 0; i < size * size; i++)
    {
        double dx = i % size - 127.5, dy = i / size - 127.5, a = 127.5 - sqrt(dx * dx + dy * dy);
        data[i * 4] = data[i * 4 + 1] = data[i * 4 + 2] = 255;
        data[i * 4 + 3] = a <= 0 ? 0 : a >= 1 ? 255 : (int)(a * 255);
    }
    number = iMakePicture(data, size, size);
    delete[] data;
    return number;
}

static void iSmoothCircle(double x, double y, double r)
{
    iPicturePart(iDisc(), x - r, y - r, 2 * r, 2 * r, 0, 0, 1, 1);
}

static void iRoundBox(double x, double y, double w, double h, double r)
{
    int disc = iDisc();
    iPicturePart(disc, x, y, r, r, 0, 0, 0.5, 0.5);
    iPicturePart(disc, x + w - r, y, r, r, 0.5, 0, 1, 0.5);
    iPicturePart(disc, x + w - r, y + h - r, r, r, 0.5, 0.5, 1, 1);
    iPicturePart(disc, x, y + h - r, r, r, 0, 0.5, 0.5, 1);
    iFilledRectangle(x + r, y, w - 2 * r, h);
    iFilledRectangle(x, y + r, r, h - 2 * r);
    iFilledRectangle(x + w - r, y + r, r, h - 2 * r);
}

static void iSmoothRing(double x, double y, double r, double thickness)
{
    float c[4];
    glGetFloatv(GL_CURRENT_COLOR, c);
    for(int side = -1; side <= 1; side += 2)
    {
        glBegin(GL_QUAD_STRIP);
        for(int i = 0; i <= 64; i++)
        {
            double a = i * 2 * 3.14159265 / 64, edge = r + side * (thickness / 2 + 0.7);
            glColor4fv(c);          glVertex2f(x + r * cos(a), y + r * sin(a));
            glColor4f(0, 0, 0, 0);  glVertex2f(x + edge * cos(a), y + edge * sin(a));
        }
        glEnd();
    }
    glColor4fv(c);
}

struct iFontInfo { int picture; double size; double letter[95][7]; };   // letter: x y w h left bottom advance
static iFontInfo iFonts[5];
static int iFontCount = 0;

static int iLoadFont(const char *name)
{
    char file[300];
    iFontInfo &f = iFonts[iFontCount];
    sprintf(file, "%.200s.png", name);
    f.picture = iLoadPicture(file);
    sprintf(file, "%.200s.txt", name);
    FILE *fp = fopen(file, "r");
    bool good = fp && fscanf(fp, "%lf", &f.size) == 1;
    for(int i = 0; good && i < 95; i++)
        for(int k = 0; k < 7; k++) good = good && fscanf(fp, "%lf", &f.letter[i][k]) == 1;
    if(fp) fclose(fp);
    if(!good) { MessageBoxA(0, file, "Missing font file", MB_ICONERROR); exit(1); }
    return iFontCount++;
}

static double iTextWidth(int font, double size, const char *text)
{
    double w = 0;
    for(; *text; text++)
        if(*text >= 32 && *text < 127) w += iFonts[font].letter[*text - 32][6];
    return w * size / iFonts[font].size;
}

// y is the line the letters stand on, as in iText.
static void iFancyText(int font, double x, double y, double size, const char *text, int align = -1)
{
    iFontInfo &f = iFonts[font];
    double scale = size / f.size;
    if(align == 0) x -= iTextWidth(font, size, text) / 2;
    if(align == 1) x -= iTextWidth(font, size, text);
    for(; *text; text++)
    {
        if(*text < 32 || *text >= 127) continue;
        double *c = f.letter[*text - 32];
        if(c[2] > 0)                                                        // one extra pixel all round keeps edges soft
            iPicturePart(f.picture, x + (c[4] - 1) * scale, y + (c[5] - 1) * scale, (c[2] + 2) * scale, (c[3] + 2) * scale,
                         (c[0] - 1) / 1024, 1 - (c[1] + c[3] + 1) / 1024, (c[0] + c[2] + 1) / 1024, 1 - (c[1] - 1) / 1024);
        x += c[6] * scale;
    }
}
