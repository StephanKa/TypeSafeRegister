#include <meta>

constexpr auto reflected_int = ^^int;
static_assert(std::meta::is_type(reflected_int));

int main()
{}