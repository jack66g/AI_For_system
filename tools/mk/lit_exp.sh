#!/bin/bash
# Does an identical string literal share one address across two compilation
# units? The language test compares such pointers; under the sanitizer it
# failed, so this tells whether the test's assumption holds there.
set -u
D=$(mktemp -d /tmp/lit-XXXXXX)
trap 'cd /; rm -rf "$D"' EXIT
cd "$D"
cat > a.c <<'EOF'
const char *other(void) { return "same text"; }
EOF
cat > m.c <<'EOF'
#include <stdio.h>
const char *other(void);
static const char *tab[] = { "same text", "another" };
int main(void)
{
	const char *p = other();

	printf("other=%p own=%p equal=%d\n", (void *)p, (void *)tab[0], p == tab[0]);
	return 0;
}
EOF
echo "--- normal build (-O2)"
cc -O2 a.c m.c -o t1 && ./t1
echo "--- sanitizer build (-O1 -fsanitize=address,undefined)"
cc -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer a.c m.c -o t2 && ./t2
echo "--- which sources include the table header"
cd "$HOME/aik-gui/wt/wt-acc3"
grep -n "#include" tests/desktop/native/test_desktop_lang.c user/desktop/native/desktop_lang.c | cut -c1-120
echo "--- the lookup itself"
sed -n "28,50p" user/desktop/native/desktop_lang.c
