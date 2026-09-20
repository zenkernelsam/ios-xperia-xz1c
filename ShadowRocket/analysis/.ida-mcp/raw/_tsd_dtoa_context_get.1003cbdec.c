// _tsd_dtoa_context_get @ 0x1003cbdec
void *tsd_dtoa_context_get()
{
  void *v0; // x0
  void *v1; // x19

  pthread_once(&stru_1007E9F00, (void (*)(void))sub_1003CBE58);
  v0 = pthread_getspecific(qword_100802FB8);
  if ( v0 )
    return v0;
  v1 = malloc(0x48u);
  jvp_dtoa_context_init((__int64)v1);
  if ( pthread_setspecific(qword_100802FB8, v1) )
    sub_100524554();
  return v1;
}
