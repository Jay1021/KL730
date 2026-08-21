//
// Created by meimei on 2025/10/20.
//

#ifndef SDK_MSI_UPDATE_H
#define SDK_MSI_UPDATE_H

// Number of update image
#define UPDATE_IMAGE_NUM    5

/****************************************************/
/**            Update Image Information            **/
/****************************************************/
typedef struct {
    char* imageBuffer;
    char* imagePath;
    int width;
    int height;
} UPDATE_IMAGE_INFO_T;


/****************************************************/
/**                  Update State                  **/
/****************************************************/
typedef enum {
    BACKUP_SYSTEM,
    UPDATE,
    REMOVE_BACKUP,
    RECOVER_BACKUP,
} UPDATE_STATE;

#endif //SDK_MSI_UPDATE_H
