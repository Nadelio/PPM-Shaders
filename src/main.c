/*
? @file main.c
? @brief Code taken from [Tsoding's PPM Video](https://gist.github.com/rexim/ef86bf70918034a5a57881456c0a0ccf) and modified to support the PAM, PGM, and PBM image formats
*/

#define _USE_MATH_DEFINES //! why the fuck does corecrt require a define tag to use M_PI????????
#define _CRT_SECURE_NO_WARNINGS //? this gets rid of the depreciated warnings for fopen and siblings
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <errno.h>
#include <string.h>
#undef _USE_MATH_DEFINES

// vendor
#include "flags.h"

// shader helpers
#include "vector.h"

#define EXIT_FAILURE 1
#define EXIT_SUCCESS 0

typedef struct { unsigned char r, g, b, a; } Color32;
typedef enum {
    PBM, // black and white color space
    PGM, // grayscale color space
    PPM, // RGB color space
    PAM  // any of the above + optional alpha channel
} IMAGE_FORMAT;
typedef enum {
    BLACKANDWHITE,       // 1 color channel and max value of 1
    GRAYSCALE,           // 1 color channel and max value of 255
    RGB,                 // 3 color channels and max value of 255 (PPM default)
    BLACKANDWHITE_ALPHA, // 2 color channels
    GRAYSCALE_ALPHA,     // 2 color channels
    RGB_ALPHA,           // 4 color channels
} TUPLTYPE;

FILE* create_frame(char* filename, size_t filename_length, IMAGE_FORMAT image_format, TUPLTYPE color_format, int width, int height, int frame);
void shader(const Vec2 fc, const Vec2 r, Vec4* o, float t);
void serialize_color(Color32* dest, const Vec4 norm_color, TUPLTYPE format);
void write_pixel(FILE* file, const Color32 color, TUPLTYPE format);
int is_white(Color32 color);
int write_pbm_pixel(FILE* file, Color32 color, int x, int width, unsigned char* packed);

void process_image_format(int count, char** args);
void process_color_format(int count, char** args);
void process_resolution_flag(int count, char** args);
void process_frame_count(int count, char** args);

const char* img_fmt_str(IMAGE_FORMAT fmt);
const char* color_fmt_str(TUPLTYPE fmt);

// defaults
IMAGE_FORMAT img_fmt = PPM;
TUPLTYPE color_fmt = RGB;
int frames = 30;
int pixelScale = 60;
int width = 16;
int height = 9;

int main(int argc, char** argv) {
    
    CLIFlag* color_fmt_flag = flags_new("color", "c", "The color format to target", 1, false, false, &process_color_format);
    if(color_fmt_flag == NULL) {
        fprintf(stderr, "Failed to create CLI flag: color\n");
        return EXIT_FAILURE;
    }

    CLIFlag* img_fmt_flag = flags_new("image", "i", "The image format to target", 1, false, true, &process_image_format);
    if(img_fmt_flag == NULL) {
        fprintf(stderr, "Failed to create CLI flag: image\n");
        return EXIT_FAILURE;
    }

    CLIFlag* res = flags_new("resolution", "r", "The resolution of the output frames (<width>, <height>, <pixel scale>)", 3, false, false, &process_resolution_flag);
    if(res == NULL) {
        fprintf(stderr, "Failed to create CLI flag: resolution\n");
        return EXIT_FAILURE;
    }

    CLIFlag* frame_count = flags_new("frames", "f", "The number of frames to render", 1, false, false, &process_frame_count);
    if(frame_count == NULL) {
        fprintf(stderr, "Failed to create CLI flag: frames\n");
        return EXIT_FAILURE;
    }

    int status = flags_parse(argc, argv);
    if(status != HELP_FLAG && status != SUCCESS) {
        flags_free(img_fmt_flag);
        flags_free(color_fmt_flag);
        flags_free_registered();
        return EXIT_FAILURE;
    }

    if(status == HELP_FLAG) return EXIT_SUCCESS; // exit early to avoid running on defaults when help flag is passed
    
    // handle invalid combinations
    if(img_fmt == PBM && color_fmt != BLACKANDWHITE) color_fmt = BLACKANDWHITE;
    if(img_fmt == PGM && color_fmt != GRAYSCALE) color_fmt = GRAYSCALE;
    if(img_fmt == PPM && color_fmt != RGB) color_fmt = RGB;

    //? PAM is compatible with every color format, so we don't have any invalid combinations to handle

    printf("Using %s image format and %s color format.\n", img_fmt_str(img_fmt), color_fmt_str(color_fmt));

    char filename[256];
    width *= pixelScale;
    height *= pixelScale;
    for(int frame = 0; frame < frames; ++frame) {
        FILE* output_frame = create_frame(filename, sizeof(filename), img_fmt, color_fmt, width, height, frame); //? `create_frame()` automatically closes `output_frame` if it reaches a failure state
        if(output_frame == NULL) { // handle failure state
            fprintf(stderr, "Failed to create a file for frame: %d\n", frame);
            flags_free(img_fmt_flag);
            flags_free(color_fmt_flag);
            flags_free_registered();
            return EXIT_FAILURE;
        }

        const Vec2 resolution = { width, height };
        const float time = ((float)frame / frames) * 2 * M_PI;

        for(int y = 0; y < height; ++y) {
            unsigned char packed = 0;
            for(int x = 0; x < width; ++x) {
                Vec2 frag_coord = { x, y };
                Vec4 output_color_norm = { 0 };

                shader(frag_coord, resolution, &output_color_norm, time);

                Color32 output_color;
                serialize_color(&output_color, output_color_norm, color_fmt);

                if(img_fmt == PBM) {
                    if(!write_pbm_pixel(output_frame, output_color, x, width, &packed)) {
                        perror("Failed to write PBM pixel");
                        fclose(output_frame);
                        flags_free(img_fmt_flag);
                        flags_free(color_fmt_flag);
                        flags_free_registered();
                        return EXIT_FAILURE;
                    }
                } else {
                    write_pixel(output_frame, output_color, color_fmt);
                }
            }
        }

        if(fclose(output_frame) != 0) {
            perror("Failed to close output frame");
            flags_free(img_fmt_flag);
            flags_free(color_fmt_flag);
            flags_free_registered();
            return EXIT_FAILURE;
        }
        printf("Generated %s (Frame: %d of %d)\n", filename, frame + 1, frames);
    }

    // clean-up
    flags_free(img_fmt_flag);
    flags_free(color_fmt_flag);
    flags_free_registered();
    return EXIT_SUCCESS;
}

void process_image_format(int count, char** args) {
    for(int i = 0; i < count; i++) {
        if(strcmp(args[i], "PPM") == 0) {
            img_fmt = PPM;
            color_fmt = RGB;
        } else if(strcmp(args[i], "PAM") == 0) {
            img_fmt = PAM;
        } else if(strcmp(args[i], "PGM") == 0) {
            img_fmt = PGM;
            color_fmt = GRAYSCALE;
        } else if(strcmp(args[i], "PBM") == 0) {
            img_fmt = PBM;
            color_fmt = BLACKANDWHITE;
        } else {
            fprintf(stderr, "Unknown image format: '%s'\n", args[i]);
        }
    }
}

void process_color_format(int count, char** args) {
    for(int i = 0; i < count; i++) {
        if(strcmp(args[i], "RGB") == 0) {
            color_fmt = RGB;
        } else if(strcmp(args[i], "RGBA") == 0) {
            color_fmt = RGB_ALPHA;
        } else if(strcmp(args[i], "G") == 0) {
            color_fmt = GRAYSCALE;
        } else if(strcmp(args[i], "GA") == 0) {
            color_fmt = GRAYSCALE_ALPHA;
        } else if(strcmp(args[i], "BW") == 0) {
            color_fmt = BLACKANDWHITE;
        } else if(strcmp(args[i], "BWA") == 0) {
            color_fmt = BLACKANDWHITE_ALPHA;
        } else {
            fprintf(stderr, "Unknown color format: '%s'\n", args[i]);
        }
    }
}

void process_resolution_flag(int count, char** args) {
    width = atoi(args[0]);
    height = atoi(args[1]);
    pixelScale = atoi(args[2]);
}

void process_frame_count(int count, char** args) { frames = atoi(args[0]); }

const char* img_fmt_str(IMAGE_FORMAT fmt) {
    switch(fmt) {
        case PPM: return "PPM";
        case PAM: return "PAM";
        case PGM: return "PGM";
        case PBM: return "PBM";
        default:  return "UNKNOWN";
    }
}

const char* color_fmt_str(TUPLTYPE fmt) {
    switch(fmt) {
        case BLACKANDWHITE:       return "BLACK AND WHITE";
        case BLACKANDWHITE_ALPHA: return "BLACK AND WHITE (TRANSPARENCY)";
        case GRAYSCALE:           return "GRAYSCALE";
        case GRAYSCALE_ALPHA:     return "GRAYSCALE (TRANSPARENCY)";
        case RGB:                 return "COLOR";
        case RGB_ALPHA:           return "COLOR (TRANSPARENCY)";
        default:                  return "UNKNOWN";
    }
}

FILE* create_frame(char* filename, size_t filename_length, IMAGE_FORMAT image_format, TUPLTYPE color_format, int width, int height, int frame) {
    FILE* output_frame;
    switch(image_format) {
        case PPM: // PPM only supports the RGB color format
            snprintf(filename, filename_length, "output/ppm/frame-%02d.ppm", frame);
            output_frame = fopen(filename, "wb");
            fprintf(output_frame, "P6\n");
            fprintf(output_frame, "%d %d\n", width, height);
            fprintf(output_frame, "255\n");
            return output_frame;
        case PAM:
            snprintf(filename, filename_length, "output/pam/frame-%02d.pam", frame);
            output_frame = fopen(filename, "wb");
            fprintf(output_frame, "P7\n");
            fprintf(output_frame, "WIDTH %d\n", width);
            fprintf(output_frame, "HEIGHT %d\n", height);
            switch(color_format) {
                case BLACKANDWHITE:
                    fprintf(output_frame, "DEPTH 1\n");
                    fprintf(output_frame, "MAXVAL 1\n");
                    fprintf(output_frame, "TUPLTYPE BLACKANDWHITE\n");
                    break;
                case BLACKANDWHITE_ALPHA:
                    fprintf(output_frame, "DEPTH 2\n");
                    fprintf(output_frame, "MAXVAL 1\n");
                    fprintf(output_frame, "TUPLTYPE BLACKANDWHITE_ALPHA\n");
                    break;
                case GRAYSCALE:
                    fprintf(output_frame, "DEPTH 1\n");
                    fprintf(output_frame, "MAXVAL 255\n");
                    fprintf(output_frame, "TUPLTYPE GRAYSCALE\n");
                    break;
                case GRAYSCALE_ALPHA:
                    fprintf(output_frame, "DEPTH 2\n");
                    fprintf(output_frame, "MAXVAL 255\n");
                    fprintf(output_frame, "TUPLTYPE GRAYSCALE_ALPHA\n");
                    break;
                case RGB:
                    fprintf(output_frame, "DEPTH 3\n");
                    fprintf(output_frame, "MAXVAL 255\n");
                    fprintf(output_frame, "TUPLTYPE RGB\n");
                    break;
                case RGB_ALPHA:
                    fprintf(output_frame, "DEPTH 4\n");
                    fprintf(output_frame, "MAXVAL 255\n");
                    fprintf(output_frame, "TUPLTYPE RGB_ALPHA\n");
                    break;
                default:
                    errno = EINVAL;
                    perror("Unrecognized color format");
                    errno = 0; // reset errno
                    fclose(output_frame);
                    return NULL;
            }
            fprintf(output_frame, "ENDHDR\n");
            return output_frame;
        case PBM: // PBM only supports the BLACKANDWHITE color format
            snprintf(filename, filename_length, "output/pbm/frame-%02d.pbm", frame);
            output_frame = fopen(filename, "wb");
            fprintf(output_frame, "P4\n");
            fprintf(output_frame, "%d %d\n", width, height);
            return output_frame;
        case PGM: // PGM only supports the GRAYSCALE color format
            snprintf(filename, filename_length, "output/pgm/frame-%02d.pgm", frame);
            output_frame = fopen(filename, "wb");
            fprintf(output_frame, "P5\n");
            fprintf(output_frame, "%d %d\n", width, height);
            fprintf(output_frame, "255\n"); // maxval
            return output_frame;
        default:
            errno = EINVAL;
            perror("Unrecognized image format");
            errno = 0; // reset errno
            fclose(output_frame);
            break;
    }
    return NULL;
}

/// Original shader by [XorDev](https://x.com/XorDev/status/1894123951401378051)
/// Deobfuscated/Degolf'd shader available in `src/shader.frag`
void shader(const Vec2 fc, const Vec2 r, Vec4* o, const float t) {
    Vec2 plasma = scalar_div_vec2(
        sub_vec2(scalar_mul_vec2(fc, 2.0f), r),
        r.y
    );

    float light = 4.0f - 4.0f * fabsf(0.7f - dot(plasma, plasma));
    Vec2 waveCoord = scalar_mul_vec2(plasma, light);

    for (int iteration = 1; iteration <= 8; ++iteration) {
        Vec2 i = { 0.0f, (float)iteration };

        Vec2 phase = add_vec2(
            scalar_mul_vec2(yx(waveCoord), (float)iteration),
            i
        );
        phase = scalar_add_vec2(phase, t);

        Vec2 step = scalar_div_vec2(cos_vec2(phase), (float)iteration);
        waveCoord = add_vec2(waveCoord, scalar_add_vec2(step, 0.7f));

        Vec4 wave = scalar_add_vec4(sin_vec4(xyyx(waveCoord)), 1.0f);
        Vec4 contribution = scalar_mul_vec4(wave, fabsf(waveCoord.x - waveCoord.y));
        add_ref_vec4(o, contribution);
    }

    // equivalent to (light - 4) - plasma.y * vec4(-1, 1, 2, 0)
    Vec4 color_shift = scalar_add_vec4(
        scalar_mul_vec4(new_vec4(-1.0f, 1.0f, 2.0f, 0.0f), -plasma.y),
        light - 4.0f
    );
    Vec4 numerator = scalar_mul_vec4(exp_vec4(color_shift), 5.0f);

    *o = tanh_vec4(div_vec4(numerator, *o));
}

void serialize_color(Color32* dest, const Vec4 norm_color, TUPLTYPE format) {
    dest->r = norm_color.x * 255; //? red channel
    dest->g = norm_color.y * 255; //? green channel
    dest->b = norm_color.z * 255; //? blue channel
    dest->a = norm_color.w * 255; //? alpha

    if(format == GRAYSCALE || format == GRAYSCALE_ALPHA) { // handle grayscale specific serialization (according to PGM specification)
        float luminance = 0.2126f * norm_color.x + 0.7152f * norm_color.y + 0.0722f * norm_color.z;
        float encoded = luminance < 0.018f
            ? 4.5f * luminance
            : 1.099f * powf(luminance, 0.45f) - 0.099f;
        dest->r = (unsigned char)(encoded * 255.0f + 0.5f);
    }
}

int color_to_int(const Color32 color) {
    return ((uint32_t)color.r << 24) |
           ((uint32_t)color.g << 16) |
           ((uint32_t)color.b << 8)  |
           (uint32_t)color.a;
}

int is_white(Color32 color) {
    unsigned int brightness = 2126u * color.r + 7152u * color.g + 722u * color.b; // magic numbers are luminosity constants, got these from a stackoverflow question
    return brightness >= 1280000u;
}

//? PBM packs bits as individual bits into bytes, so that needs to be handled as an exception to normal pixel encoding
int write_pbm_pixel(FILE* file, Color32 color, int x, int width, unsigned char* packed) {
    if(!is_white(color)) {
        *packed |= (unsigned char)(1u << (7 - x % 8));
    }
    if(x % 8 == 7 || x == width - 1) {
        if(fputc(*packed, file) == EOF) {
            return 0;
        }
        *packed = 0;
    }
    return 1;
}

void write_pixel(FILE* file, const Color32 color, TUPLTYPE format) {
    switch(format) {
        case BLACKANDWHITE: //? Since PBM has a special handler for encoding, this is only used by the PAM format
            fputc(is_white(color), file);
            break;
        case BLACKANDWHITE_ALPHA:
            unsigned int gray = 299 * color.r + 587 * color.g + 114 * color.b; // magic numbers are rgb weights for brightness, got these from a stackoverflow question
            fputc(gray >= 128000 ? 1 : 0, file); // 0 black, 1 white
            fputc(color.a >= 128 ? 1 : 0, file);   // 0 transparent, 1 opaque
            break;
        case GRAYSCALE:
        case GRAYSCALE_ALPHA:
            fputc(color.r, file);
            if(format == GRAYSCALE_ALPHA) {
                fputc(color.a, file);
            }
            break;
        case RGB:
            fputc(color.r, file);
            fputc(color.g, file);
            fputc(color.b, file);
            break;
        case RGB_ALPHA:
            fputc(color.r, file);
            fputc(color.g, file);
            fputc(color.b, file);
            fputc(color.a, file);
            break;
        default:
            errno = EINVAL;
            perror("Unrecognized color format");
            errno = 0; // reset errno
            break;
    }
}