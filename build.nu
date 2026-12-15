#!/usr/bin/env nu

def main [image_format: string = "PPM", color_format: string = "RGB", width: number = 16, height: number = 9, pixel_scale: number = 60, frame_count: number = 60] {
    let image_format = (if $image_format == "" { "PPM" } else { $image_format } | str upcase)
    let color_format = (if $color_format == "" { "RGB" } else { $color_format } | str upcase)
    let width = (if $width == "" { 16 } else { $width })
    let height = (if $height == "" { 9 } else { $height })
    let pixel_scale = (if $pixel_scale == "" { 60 } else { $pixel_scale })
    let frame_count = (if $frame_count == "" { 60 } else { $frame_count })

    mkdir build
    ^clang -Iinclude -Ivendor src/main.c src/vector.c vendor/flags.c -o build/main.exe
    if $env.LAST_EXIT_CODE != 0 { exit $env.LAST_EXIT_CODE }

    ^./build/main.exe --image $image_format --color $color_format --resolution $width $height $pixel_scale --frames $frame_count
    if $env.LAST_EXIT_CODE != 0 { exit $env.LAST_EXIT_CODE }

    if (which ffmpeg | is-empty) {
        print --stderr "ffmpeg is required to generate video_output.mp4"
        exit 1
    }

    let extension = ($image_format | str downcase)
    ^ffmpeg -y -i (["output/" $"($extension)/frame-%02d.($extension)"] | path join) -r 60 (["output" "video_output.mp4"] | path join)
    if $env.LAST_EXIT_CODE != 0 { exit $env.LAST_EXIT_CODE }
    print "Generated video from frames"

    try {
        let files = (["ppm" "pam" "pgm" "pbm"] | each {|ext| glob $"output/($ext)/*.($ext)" } | flatten)
        if not ($files | is-empty) {
            rm --force ...$files
        }
        print "Cleaned up temporary image files"
    } catch {|err|
        print --stderr $"Some temporary image files could not be removed: ($err.msg)"
    }
}
