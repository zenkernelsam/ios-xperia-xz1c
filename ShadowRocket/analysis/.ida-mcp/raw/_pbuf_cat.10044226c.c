// _pbuf_cat @ 0x10044226c
_QWORD *__fastcall pbuf_cat(_QWORD *result, __int64 a2)
{
  _QWORD *v2; // x9
  _QWORD *v3; // x8

  if ( result && a2 )
  {
    v2 = (_QWORD *)*result;
    if ( *result )
    {
      do
      {
        v3 = v2;
        *((_WORD *)result + 8) += *(_WORD *)(a2 + 16);
        v2 = (_QWORD *)*v2;
        result = v3;
      }
      while ( v2 );
    }
    else
    {
      v3 = result;
    }
    *((_WORD *)v3 + 8) += *(_WORD *)(a2 + 16);
    *v3 = a2;
  }
  return result;
}
