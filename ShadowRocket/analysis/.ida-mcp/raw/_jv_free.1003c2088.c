// _jv_free @ 0x1003c2088
void __fastcall jv_free(unsigned __int8 a1, _QWORD *a2)
{
  unsigned int v3; // w8
  bool v4; // zf
  void *v5; // x0

  v3 = a1 & 0xF;
  if ( v3 > 4 )
  {
    switch ( v3 )
    {
      case 5u:
        sub_1003C4E34(a1, a2);
        break;
      case 7u:
        sub_1003C4E68(a1, a2);
        break;
      case 6u:
        sub_1003C4DAC(a1, a2);
        break;
    }
    return;
  }
  if ( (a1 & 0xF) != 0 )
  {
    if ( v3 != 4 )
      return;
    if ( (a1 & 0xF4) != 0x94 )
      return;
    v4 = (*(_DWORD *)a2)-- == 1;
    if ( !v4 )
      return;
    if ( a1 != 148 )
      sub_1005235D0();
    v5 = (void *)a2[2];
    if ( v5 )
      jv_mem_free(v5);
LABEL_20:
    jv_mem_free(a2);
    return;
  }
  if ( a1 == 128 )
  {
    v4 = (*(_DWORD *)a2)-- == 1;
    if ( v4 )
    {
      jv_free(a2[1], a2[2]);
      goto LABEL_20;
    }
  }
}
