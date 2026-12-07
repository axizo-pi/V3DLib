//
// Main Page for doxygen documentation.
// Put here because this file is the main entry point for the library.
//

/** \mainpage V3DLib Source Documentation !

Central location for global source documentation; it also applies to derived projects.

This documentation is by no means complete; I'm filling it in as I go, because

<b>&nbsp;&nbsp;&nbsp;&nbsp;I DON'T RECALL WTF I WAS THINKING WHEN I STARTED (2022)</b>.

This is for personal benefit only. Eventually, this will benefit you too.

==========================
Doxygen Wisdom
--------------

- Entities that are members of classes are only documented if their class is documented.
- Entities declared at namespace scope are only documented if their namespace is documented.
- Entities declared at file scope are only documented if their file is documented.

==========================
C++ Notes
---------

Source: https://git-scm.com/book/en/v2/Git-Tools-Submodules

This looks quite useful for e.g. kernel functions, which can have intricate
templated types. E.g.:

~~~
void mandelbrot_kernel(
  Float topLeftReal, Float topLeftIm,
  Float offsetX, Float offsetY,
  Int numStepsWidth, Int numStepsHeight,
  Int numIterations,
  Int::Ptr result,
  Int num_repeats
);
        
// Using double braces, e.g. `decltype((x))`, will create the lvalue const version
using KernelType = decltype(mandelbrot_kernel);

void run_qpu_kernel(KernelType &kernel) {
  ...
}

~~~

==========================
Git Notes
---------

## Merge branch to `main`

Source: https://stackoverflow.com/a/76501963/1223531

    > git checkout main
    > git merge <other_branch>

`other_branch` can be a detached head.

## Adding subprojects

Source: [Git Tools Submodules](https://git-scm.com/book/en/v2/Git-Tools-Submodules)

Following error:

    fatal: You are on a branch yet to be born

... occurs because `git` assumes branch `master` in the subproject.
Explicitly add the branch when initializing the subproject:

    > git submodule add -b main --force ssh://backup/home/git_masters/Global

- Note parameter `-b main`, which states the branch
- I needed the `--force` parameter to override previous failed add. YMMV

## Including subprojects

I don't get it; it's possible to compile `V3DLib` **and** run the unit tests
_without_ loading the subproject code (notably `Global`).
Is the main git repo smart enough to load and compile the subprojects invisibly?

It all works fine, but the subproject code is not present. Confused....

To explicitly load the subproject:

- In base dir of project:

~~~
> git submodule init
> git submodule update
~~~

*/
