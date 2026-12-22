// Faux Android : JNI factice + touchers lus dans un FIFO ($SIM_FIFO)
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <jni.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>
static long zero() { return 1; }
static const char *utf( JNIEnv *, jstring, jboolean * ) { return "fr_FR"; }
static jfloat dens( JNIEnv *, jobject, jmethodID, va_list ) { return 3.75f; }
static jboolean fbool( JNIEnv *, jobject, jmethodID, va_list ) { return 0; }
static JNINativeInterface_ tbl;
static JNIEnv_ envv;
extern "C" void *SDL_AndroidGetJNIEnv() {
    if( !envv.functions ) {
        void **p = reinterpret_cast<void **>( &tbl );
        for( size_t i = 0; i < sizeof( tbl ) / sizeof( void * ); i++ ) p[i] = reinterpret_cast<void *>( zero );
        tbl.GetStringUTFChars = utf; tbl.CallFloatMethodV = dens; tbl.CallBooleanMethodV = fbool;
        envv.functions = &tbl;
    }
    return &envv;
}
extern "C" void *SDL_AndroidGetActivity() { return &envv; }
extern "C" const char *SDL_AndroidGetExternalStoragePath() { return getenv( "SIM_DIR" ); }
static void fin( Uint32 t, float x, float y, int id ) {
    int w = atoi( getenv( "SIM_W" ) ), h = atoi( getenv( "SIM_H" ) );
    SDL_Event e; memset( &e, 0, sizeof e );
    e.type = t; e.tfinger.fingerId = id; e.tfinger.x = x / w; e.tfinger.y = y / h; e.tfinger.pressure = 1;
    SDL_PushEvent( &e );
}
static void loop() {
    for( ;; ) {
        std::ifstream f( getenv( "SIM_FIFO" ) );
        std::string l;
        while( std::getline( f, l ) ) {
            std::istringstream s( l ); std::string c; float x = 0, y = 0, x2 = 0, y2 = 0; int ms = 60;
            s >> c;
            if( c == "tap" || c == "hold" ) {
                if( c == "hold" ) ms = 900;
                s >> x >> y; fin( SDL_FINGERDOWN, x, y, 0 ); SDL_Delay( ms ); fin( SDL_FINGERUP, x, y, 0 );
            } else if( c == "drag" ) {
                s >> x >> y >> x2 >> y2; fin( SDL_FINGERDOWN, x, y, 0 );
                for( int i = 1; i <= 25; i++ ) { SDL_Delay( 16 ); fin( SDL_FINGERMOTION, x + ( x2 - x )*i / 25, y + ( y2 - y )*i / 25, 0 ); }
                fin( SDL_FINGERUP, x2, y2, 0 );
            } else if( c == "text" ) {
                std::string t; s >> t; SDL_Event e; memset( &e, 0, sizeof e ); e.type = SDL_TEXTINPUT;
                strncpy( e.text.text, t.c_str(), 31 ); SDL_PushEvent( &e );
            } else if( c == "key" ) {
                s >> ms; SDL_Event e; memset( &e, 0, sizeof e ); e.type = SDL_KEYDOWN; e.key.keysym.sym = ms; e.key.state = 1; SDL_PushEvent( &e );
                e.type = SDL_KEYUP; e.key.state = 0; SDL_PushEvent( &e );
            }
        }
    }
}
extern "C" int SDL_main( int, char ** );
int main( int c, char **v ) { SDL_SetMainReady(); std::thread( loop ).detach(); return SDL_main( c, v ); }
#include <dlfcn.h>
extern "C" SDL_Window *SDL_CreateWindow( const char *t, int, int, int, int, Uint32 f ) {
    auto r = reinterpret_cast<SDL_Window *( * )( const char *, int, int, int, int, Uint32 )>( dlsym( RTLD_NEXT, "SDL_CreateWindow" ) );
    return r( t, 0, 0, atoi( getenv( "SIM_W" ) ), atoi( getenv( "SIM_H" ) ), f & ~SDL_WINDOW_MAXIMIZED );
}
static SDL_bool ti = SDL_FALSE;
extern "C" SDL_bool SDL_IsTextInputActive() { return ti; }
extern "C" void SDL_StartTextInput() { ti = SDL_TRUE; }
extern "C" void SDL_StopTextInput() { ti = SDL_FALSE; }
