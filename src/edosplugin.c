// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
extern int increment;
extern int add(int,int);
static int calls;
static int (*op)(int,int)=add;
int next_value(int value) { return op(value,increment)+calls++; }
