#ifdef GIN_EXPORTS
#define GIN_API __declspec(dllexport)
#else
#define GIN_API __declspec(dllimport)
#endif
