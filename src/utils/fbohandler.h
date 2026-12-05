#ifndef FBOHANDLER_H
#define FBOHANDLER_H

#include <GL/glew.h>
class FBOHandler
{
public:
    FBOHandler();
    GLuint m_fbo = 0;
    GLuint m_fbo_texture = 0;
    GLuint m_fbo_renderbuffer = 0; //depthStencil = 0;
    int m_fbo_width = 0, m_fbo_height = 0;
    void makeFBO(int w, int h);
    void resizeFBO(int w, int h);
    void destroyFBO();
};

#endif // FBOHANDLER_H
