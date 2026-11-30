#include <stdlib.h>
const char*platform_data_dir(void){const char*p=getenv("TEST_CARD_DIR");return p?p:".";}
