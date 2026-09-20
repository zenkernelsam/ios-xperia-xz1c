// _BrotliEncoderDestroyInstance @ 0x100203748
_QWORD *__fastcall BrotliEncoderDestroyInstance(_QWORD *result)
{
  _QWORD *v1; // x19
  __int64 v2; // x20
  __int64 v3; // x1
  __int64 (__fastcall *v4)(__int64, _QWORD *); // [xsp+8h] [xbp-18h]

  if ( result )
  {
    v1 = result;
    v4 = (__int64 (__fastcall *)(__int64, _QWORD *))result[17];
    v2 = result[18];
    sub_100209C40(result + 16, result[45]);
    v1[45] = 0;
    sub_100209C40(v1 + 16, v1[27]);
    v1[27] = 0;
    sub_100209C40(v1 + 16, v1[24]);
    v1[24] = 0;
    v3 = v1[19];
    if ( v3 )
    {
      sub_100209C40(v1 + 16, v3);
      v1[19] = 0;
    }
    sub_100209C40(v1 + 16, v1[558]);
    v1[558] = 0;
    sub_100209C40(v1 + 16, v1[673]);
    v1[673] = 0;
    sub_100209C40(v1 + 16, v1[674]);
    v1[674] = 0;
    return (_QWORD *)v4(v2, v1);
  }
  return result;
}
