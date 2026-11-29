#include <stdint.h>
extern const unsigned char assets_blob[];
#define board_pixels ((const uint32_t*)(assets_blob+0))
#define title_pixels ((const uint32_t*)(assets_blob+8294400))
#define menu_pixels ((const uint32_t*)(assets_blob+16588800))
#define score_0 ((const unsigned char*)(assets_blob+24883200))
#define score_1 ((const unsigned char*)(assets_blob+24910848))
#define score_2 ((const unsigned char*)(assets_blob+24938496))
#define score_3 ((const unsigned char*)(assets_blob+24966144))
#define score_4 ((const unsigned char*)(assets_blob+24993792))
#define score_5 ((const unsigned char*)(assets_blob+25021440))
#define score_6 ((const unsigned char*)(assets_blob+25049088))
#define score_7 ((const unsigned char*)(assets_blob+25076736))
#define score_8 ((const unsigned char*)(assets_blob+25104384))
#define score_9 ((const unsigned char*)(assets_blob+25132032))
#define countdown_0 ((const unsigned char*)(assets_blob+25159680))
#define countdown_1 ((const unsigned char*)(assets_blob+25171968))
#define countdown_2 ((const unsigned char*)(assets_blob+25184256))
#define countdown_3 ((const unsigned char*)(assets_blob+25196544))
#define countdown_4 ((const unsigned char*)(assets_blob+25208832))
#define countdown_5 ((const unsigned char*)(assets_blob+25221120))
#define countdown_6 ((const unsigned char*)(assets_blob+25233408))
#define countdown_7 ((const unsigned char*)(assets_blob+25245696))
#define countdown_8 ((const unsigned char*)(assets_blob+25257984))
#define countdown_9 ((const unsigned char*)(assets_blob+25270272))
#define font_22 ((const unsigned char*)(assets_blob+25282560))
#define font_28 ((const unsigned char*)(assets_blob+25466100))
#define font_36 ((const unsigned char*)(assets_blob+25703220))
#define font_48 ((const unsigned char*)(assets_blob+26022420))
#define font_64 ((const unsigned char*)(assets_blob+26487540))
#define font_96 ((const unsigned char*)(assets_blob+27189780))
#define mallet_0 ((const unsigned char*)(assets_blob+28512180))
#define mallet_1 ((const unsigned char*)(assets_blob+28569780))
#define mallet_2 ((const unsigned char*)(assets_blob+28627380))
#define mallet_3 ((const unsigned char*)(assets_blob+28684980))
#define mallet_4 ((const unsigned char*)(assets_blob+28742580))
#define mallet_5 ((const unsigned char*)(assets_blob+28800180))
#define mallet_6 ((const unsigned char*)(assets_blob+28857780))
#define mallet_7 ((const unsigned char*)(assets_blob+28915380))
#define mallet_8 ((const unsigned char*)(assets_blob+28972980))
#define puck_0 ((const unsigned char*)(assets_blob+29030580))
#define puck_1 ((const unsigned char*)(assets_blob+29067444))
#define audio_music ((const int16_t*)(assets_blob+29104308))
#define AUDIO_MUSIC_COUNT 6778368
#define AUDIO_MUSIC_RATE 22050
#define audio_hit ((const int16_t*)(assets_blob+42661044))
#define AUDIO_HIT_COUNT 3072
#define AUDIO_HIT_RATE 18519
#define audio_hit_soft ((const int16_t*)(assets_blob+42667188))
#define AUDIO_HIT_SOFT_COUNT 1024
#define AUDIO_HIT_SOFT_RATE 18518.51851851852
#define audio_start ((const int16_t*)(assets_blob+42669236))
#define AUDIO_START_COUNT 32256
#define AUDIO_START_RATE 18518.51851851852
#define audio_win ((const int16_t*)(assets_blob+42733748))
#define AUDIO_WIN_COUNT 148480
#define AUDIO_WIN_RATE 18518.51851851852
typedef struct {int size,w,h;const unsigned char *pixels;int advance[95];} Font;
static const Font fonts[]={{22,42,46,font_22,{7,9,10,18,14,21,17,6,9,9,11,18,7,8,7,7,14,14,14,14,14,14,14,14,14,14,7,7,18,18,18,12,22,15,15,15,17,14,13,17,17,6,6,14,12,19,16,17,13,17,15,14,13,16,15,22,15,13,15,9,7,9,18,11,11,13,14,12,14,14,8,14,14,6,6,13,6,21,14,13,14,14,9,11,9,14,13,18,13,13,12,14,7,14,18}},{28,48,52,font_28,{9,11,13,23,18,27,22,8,11,11,14,23,9,10,9,9,18,18,18,18,18,18,18,18,18,18,9,9,23,23,23,15,28,19,19,20,22,18,16,22,21,8,8,18,16,24,21,22,17,22,19,18,17,20,19,28,19,17,19,11,9,11,23,14,14,17,18,15,18,17,10,18,18,8,8,16,8,27,18,17,18,18,12,15,11,18,17,23,17,17,15,18,9,18,23}},{36,56,60,font_36,{13,16,19,30,25,34,32,11,17,17,19,30,13,15,13,13,25,25,25,25,25,25,25,25,25,25,13,13,30,30,30,21,36,28,30,29,31,27,26,31,34,17,17,31,25,40,33,31,27,31,30,26,27,31,28,40,28,26,26,17,13,17,30,18,18,23,25,22,25,23,15,25,26,14,13,25,14,38,26,24,25,25,19,20,17,26,21,31,21,21,20,23,13,23,30}},{48,68,72,font_48,{17,21,25,40,33,46,43,15,23,23,25,40,17,20,17,18,33,33,33,33,33,33,33,33,33,33,18,18,40,40,40,28,48,37,41,38,42,37,34,41,45,22,23,42,34,53,44,42,36,42,40,35,36,42,37,54,37,34,35,23,18,23,40,24,24,31,34,29,34,31,21,34,35,18,17,33,18,51,35,32,34,34,25,27,22,35,28,41,29,28,27,31,17,31,40}},{64,84,88,font_64,{22,28,33,54,45,61,58,20,30,30,33,54,22,27,22,23,45,45,45,45,45,45,45,45,45,45,24,24,54,54,54,38,64,50,54,51,56,49,45,55,60,30,30,56,45,71,58,56,48,56,53,46,48,56,50,72,50,46,47,30,23,30,54,32,32,41,45,39,45,41,28,45,47,24,23,44,24,68,47,43,45,45,34,36,30,47,37,55,38,37,36,41,23,41,54}},{96,116,120,font_96,{33,42,50,80,67,91,87,29,45,45,50,80,33,40,33,35,67,67,67,67,67,67,67,67,67,67,35,35,80,80,80,56,96,74,81,76,83,73,68,82,91,45,45,83,68,106,88,84,72,84,80,69,71,84,74,108,74,69,70,45,35,45,80,48,48,62,67,58,67,61,41,67,70,36,35,67,36,102,70,64,67,67,51,54,44,70,56,83,57,56,55,62,35,62,80}}};
static const unsigned char *mallet_art[]={mallet_0,mallet_1,mallet_2,mallet_3,mallet_4,mallet_5,mallet_6,mallet_7,mallet_8};
static const unsigned char *score_art[]={score_0,score_1,score_2,score_3,score_4,score_5,score_6,score_7,score_8,score_9};
static const unsigned char *countdown_art[]={countdown_0,countdown_1,countdown_2,countdown_3,countdown_4,countdown_5,countdown_6,countdown_7,countdown_8,countdown_9};
