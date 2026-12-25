// picturefiles.h : pictures of the program as PNG files, to compare them with those of pc-ref
#pragma once
namespace gfx { struct Surface; }
// part: one of several pictures of the same tick (VCS_REPLAY), 0000100-1.png; -1: the last one or the only one
// VCS_PNG=DIRECTORY VCS_PNG_FROM=FIRST VCS_PNG_EVERY=N or VCS_PNG_LIST="250 1600", with the names of pc-ref (0000100.png = picture 100 of the state line). Otherwise nothing happens
void SavePicture(gfx::Surface *picture, int part = -1);
