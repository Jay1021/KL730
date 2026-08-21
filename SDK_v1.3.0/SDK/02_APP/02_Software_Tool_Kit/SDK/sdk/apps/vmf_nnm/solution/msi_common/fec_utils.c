//
// Created by meimei on 2025/11/25.
//

#include "include/fec_utils.h"

/**
 * EFC method int to string
 *
 * @param fecMethod
 * @return [char*]
 */
const char* fecMethodIntToStr(int fecMethod) {
    switch (fecMethod) {
        case 0:  return "GTR";
        case 1:  return "CGE";
        default: return "None";
    }
}

/**
 * FEC mode int to string
 *
 * @param fecMode
 * @return [char*]
 */
const char* fecModeIntToStr(int fecMode) {
    switch (fecMode) {
        case 0:  return "Original";
        case 1:  return "Region";
        case 2:  return "180 all direction";
        case 3:  return "180 one Direction";
        case 4:  return "PT Mode";
        default: return "None";
    }
}

/**
 * FEC app type int to string
 *
 * @param fecAppType
 * @return [char*]
 */
const char* fecAppTypeIntToStr(int fecAppType) {
    switch (fecAppType) {
        case 0:  return "ceiling";
        case 1:  return "table";
        case 2:  return "wall";
        default: return "None";
    }
}
