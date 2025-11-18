Copyright Darius-Andrei Constantin 311CAa 2023-2024

# Image Editor

This is a command-line program designed to edit netpbm images (including
[the PBM format](https://en.wikipedia.org/wiki/Netpbm#PBM_example)). With it,
images can be edited through a wide range of commands such as loading images,
selecting image regions, displaying histograms, equalizing, rotating, and
cropping image, applying kernel filters, and saving modified images.

## Installation

To use Image Editor, follow these steps:

1. Clone the repository or download the program files.

2. Open a command-line interface and navigate to the program's directory.

3. Compile the program by running `make`.

## Usage

To start Image Editor, open a command-line interface and navigate to the
program's directory. Then, run the following command:

```
./image_editor
```

Once the program is running, you can interact with it using the command-line
interface. The available commands are:

-  `LOAD <file>`: Loads an image from the specified file.

-  `SELECT <x1> <y1> <x2> <y2>`: Selects the pixels of the image inside the
intervals [x1, x2) and [y1, y2). The values will be automatically sorted

-  `SELECT ALL`: Selects the entire image.

-  `HISTOGRAM <x> <y>`: Displays the histogram of the image using x stars and y
bins for black and white images.

-  `EQUALIZE`: Equalizes a black and white image.

-  `ROTATE <angle>`: Rotates the whole image if the entire area is selected or
rotates only the selection by the specified angle if the area is square. Valid
angles are positive and negative multiples of 90.

-  `CROP`: Crops the selected area of the image, replacing the current image
with the cropped one.

-  `APPLY <filter>`: Applies a kernel filter over the selected area of the
current image. Available parameters are EDGE, SHARPEN, BLUR, and GAUSSIAN_BLUR.

-  `SAVE <file>`: Saves the current image and its modifications using the
specified filename (including the path).

-  `EXIT`: Exits the program, unless no image has been previously loaded.

Please note that the commands should be entered exactly as shown, with the
appropriate arguments provided where necessary.

## Step-by-step example

1. Loading an image (in this case, of type grayscale):

```
LOAD example_image.pgm
```

2. Displaying a histogram:

```
HISTOGRAM 10 5
```

3. Equalizing the image:

```
EQUALIZE
```

4. Rotating the image:

```
ROTATE 90
```

5. Selecting a region:

```
SELECT 10 20 100 200
```

6. Cropping the selection:

```
CROP
```

7. Applying a kernel filter (in the case of grayscale images, no filter will be
applied):

```
APPLY EDGE
```

8. Saving the modified image:

```
SAVE modified_image.pbm
```

9. Exiting the program:

```
EXIT
```

## Notable implementations
- For the parsing of commands, there exist an enum that defines each command of
the program (for the use in a switch statement) and an array of strings that
contains these commands in exactly the same order. When a line of text (ending
in the newline character) is typed, the first word is extracted and passed,
along with the array of strings, to a decoding function, which returns the
index of the element to which it is equal (the same value of the command in the
enum), or -1 otherwise. This makes it easy to add new functionality to the
program, while keeping the code tidy.

- Loading images is initally done through reading line by line from the desired
file (if found) to extract the format data of the image, its size, and
potentially brightest channel value, after which the pixel data is read value
by value (through converting each token delimited by space or newline to a
number using atoi() for ASCII files or through reading each byte as an unsigned
char for binary files).

- Displaying a histogram based on a given amount of stars and bins reuses the
memory created for the whole histogram of the image as such: after calculating
the histogram, the first bin (of size n) will contain the first 256 / n values
of the histogram array, thus those values will become unnecessary after
determining the first bin, allowing us to store its value at any index inside
[0, 256 / n - 1]. The program chooses the index 0, and will continue to store
the value of the other bins in the remaning space (which continues growing with
each bin because the next 256 / n values always become useless). After all bins
are calculated, the memory is reallocated to the new size.

- The rotate command clamps any multiple of 90 inside [0, 270], then rotates the
selected region by 90 degrees a number of times equal to the division of the
resulting angle and 90.

- Images and matrices are implemented using structs allocated through
constructor-like functions. Their deletion (and freeing of the allocated memory)
is also done through the use of functions written defensively, guarding against
accidental double freeing.

- Functions that do not return useful data which can be further used for
processing return their success status through integers, where SUCCESS (= 0)
represents a successful execution of the called function. These codes can be
used for fast debugging.