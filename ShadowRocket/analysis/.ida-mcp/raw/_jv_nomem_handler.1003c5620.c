// _jv_nomem_handler @ 0x1003c5620
_QWORD *__fastcall jv_nomem_handler(__int64 a1, __int64 a2)
{
  __int64 v4; // x0
  _QWORD *result; // x0

  v4 = pthread_once(&stru_1007E9EF0, (void (*)(void))sub_1003C5678);
  sub_1003C56B8(v4);
  result = pthread_getspecific(qword_100802FB0);
  if ( !result )
    sub_100524140(a2, a1);
  *result = a1;
  result[1] = a2;
  return result;
}
