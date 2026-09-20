// _VLESS_ENC_has_transport_pending @ 0x1004c991c
_QWORD *__fastcall VLESS_ENC_has_transport_pending(_QWORD *result)
{
  _QWORD *v1; // x19

  if ( result )
  {
    v1 = result;
    return (_QWORD *)(result[118]
                   || result[121]
                   || result[110] > result[111]
                   || result[113]
                   || result[2] && sub_1002A38F4()
                   || v1[3] && sub_1002A38F4());
  }
  return result;
}
