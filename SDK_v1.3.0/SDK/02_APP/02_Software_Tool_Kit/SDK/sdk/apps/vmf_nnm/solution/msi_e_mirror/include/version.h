//
// Created by meimei on 2025/8/26.
//

#ifndef SDK_VERSION_H
#define SDK_VERSION_H


/****************************************************/
/**                    Version                     **/
/****************************************************/
#define VERSION_MAJOR   1
#define VERSION_MINOR   7
#define VERSION_PATCH   2
#define BUILD_DATE      "2336"


/****************************************************/
/**                    App Mode                    **/
/****************************************************/
// "-alpha" : internal test
// "-beta"  : external test
// ""       : production
#define APP_MODE  "-beta"


/****************************************************/
/**                 Full Version                   **/
/****************************************************/
#define VERSION_STR(x)    #x
#define VERSION_TOSTR(x)  VERSION_STR(x)

#define VERSION  VERSION_TOSTR(VERSION_MAJOR) "." VERSION_TOSTR(VERSION_MINOR) "." VERSION_TOSTR(VERSION_PATCH) "." BUILD_DATE APP_MODE

#endif //SDK_VERSION_H
