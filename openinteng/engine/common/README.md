# openinteng/engine/common/

One header that every part of the editor may use: `real_numbers.h`, telling a real number from "not a number" and from endless by its bits. It has a folder of its own because the game has a header of the same name (`avpx/avpx/engine/maths/real_numbers.h`): the order of the include folders decides which one a file gets.

## What it may use, and what uses it

Uses nothing of the editor's but engine/common/ and platform/shared/ (the window seam every system answers): everything else may use it.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: none
- included by: `engine/model` 5, `modes/shared/fields` 3, `modes/shared/widgets` 1 (9 in all)
- against the rule above: nothing

## Main files

Each in its own words (the first sentence of its header).

- `real_numbers` (.h): Telling a real number from "not a number" and from endless, by its bits
