CC=gcc
FLAGS=-Wall -Wextra -lm
TARGETS=image_editor
FILES=image_editor.c utils.c image.c matrix.c

build: $(TARGETS)

image_editor:
	$(CC) $(FILES) -o image_editor $(FLAGS)

clean:
	rm -rf $(TARGETS)

run:
	./image_editor