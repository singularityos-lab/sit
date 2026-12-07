#pragma once

#include <sit/sit.h>

#define SIT_TYPE_PAGE_THUMBNAIL (sit_page_thumbnail_get_type ())
G_DECLARE_FINAL_TYPE (SitPageThumbnail, sit_page_thumbnail, SIT, PAGE_THUMBNAIL, SitWidget)

SitPageThumbnail * sit_page_thumbnail_new          (void);
void               sit_page_thumbnail_set_page_num (SitPageThumbnail *self,
                                                    int               page_num);
int                sit_page_thumbnail_get_page_num (SitPageThumbnail *self);

