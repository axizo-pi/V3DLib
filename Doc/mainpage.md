# V3DLib Source Documentation

Main page for global source documentation, used in `doxygen` output. It also applies to derived projects.

This documentation is by no means complete; I'm filling it in as I go, because

<b>&nbsp;&nbsp;&nbsp;&nbsp;I DON'T RECALL WTF I WAS THINKING WHEN I STARTED (2022)</b>.

This is for personal benefit only. Hopefully, this will benefit you too.

==========================

Doxygen Wisdom
--------------

- Entities that are members of classes are only documented if their class is documented.
- Entities declared at namespace scope are only documented if their namespace is documented.
- Entities declared at file scope are only documented if their file is documented.

### Structural commands

Add the name in context if it doesn't work correctly.

* `@struct` to document a C-struct.
* `@union` to document a union.
* `@enum` to document an enumeration type.
* `@fn` to document a function.
* `@var` to document a variable or typedef or enum value.
* `@def` to document a `#define`.
* `@typedef` to document a type definition.
* `@file` to document a file.
* `@namespace` to document a namespace.
* `@package` to document a Java package.
* `@interface` to document an IDL interface.

Also:

* `@internal` to hide from output


Empirical observation:

- '///' In code will be added to function comment.

==========================

C++ Notes
---------

### Use of decltype()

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

### Merge to branch main

Source: https://stackoverflow.com/a/76501963/1223531

    > git checkout main
    > git merge <other_branch>

Param `other_branch` can be a detached head.

### Adding submodules

**Note:** Ditched submodules in favor of direct `git clone` operations for subprojects.
          I have two main repo's and initializing submodules proved arduous.

Source: [Git Tools Submodules](https://git-scm.com/book/en/v2/Git-Tools-Submodules)

Following error:

    fatal: You are on a branch yet to be born

... occurs because `git` assumes branch `master` in the subproject.
Explicitly add the branch when initializing the subproject:

    > git submodule add -b main --force ssh://backup/home/git_masters/Global

- Note parameter `-b main`, which states the branch
- I needed the `--force` parameter to override previous failed add. YMMV

### Including subprojects

To explicitly load the subproject:

- In base dir of project:

~~~
> git submodule init
> git submodule update
~~~

This went completely awry; avoided the problem by just using `git clone`.
