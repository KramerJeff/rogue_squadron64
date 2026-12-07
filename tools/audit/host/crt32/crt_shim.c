/* The two libc_nonshared.a functions the i386 sanitizer runtime needs (libc6-dev-i386 is not installed). */
extern void *__dso_handle;
int __cxa_atexit(void (*)(void *), void *, void *);
int __register_atfork(void (*)(void), void (*)(void), void (*)(void), void *);

int atexit(void (*f)(void)) {
    return __cxa_atexit((void (*)(void *))f, 0, __dso_handle);
}

int pthread_atfork(void (*prepare)(void), void (*parent)(void), void (*child)(void)) {
    return __register_atfork(prepare, parent, child, __dso_handle);
}
