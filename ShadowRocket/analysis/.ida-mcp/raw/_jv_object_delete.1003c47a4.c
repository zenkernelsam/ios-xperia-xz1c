// _jv_object_delete @ 0x1003c47a4
__int64 __fastcall jv_object_delete(char a1, __int64 a2, __int64 a3, _QWORD *a4)
{
  __int64 v6; // x21
  __int64 v7; // x1
  __int64 v8; // x22
  _DWORD *v9; // x24
  int v10; // w23
  __int64 v11; // x0
  unsigned int *v12; // x25

  if ( (a1 & 0xF) != 7 )
    sub_100523DFC();
  if ( (a3 & 0xF) != 5 )
    sub_100523E24();
  v6 = sub_1003C53C8();
  v8 = v7;
  v9 = (_DWORD *)sub_1003C52E8(v6, v7);
  v10 = sub_1003C3D9C(a3, a4);
  v11 = sub_1003C4D5C(v6, v8, (unsigned int)*v9);
  if ( v11 )
  {
    while ( 1 )
    {
      v12 = (unsigned int *)v11;
      if ( v10 == *(_DWORD *)(v11 + 4) )
      {
        if ( (unsigned int)sub_1003C4F20(a3, a4, *(_QWORD *)(v11 + 8), *(_QWORD *)(v11 + 16)) )
          break;
      }
      v11 = sub_1003C4D5C(v6, v8, *v12);
      v9 = v12;
      if ( !v11 )
        goto LABEL_9;
    }
    *v9 = *v12;
    sub_1003C4E34(*((_QWORD *)v12 + 1), *((void **)v12 + 2));
    *(_OWORD *)(v12 + 2) = JV_NULL;
    jv_free(*((_QWORD *)v12 + 3), *((_QWORD **)v12 + 4));
  }
LABEL_9:
  jv_free(a3, a4);
  return v6;
}
