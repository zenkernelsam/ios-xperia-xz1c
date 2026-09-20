// -[DLWDoqSocket notifyDidReceiveBuffer:length:ctx:] @ 0x1001ccec0 size=0x160
void __cdecl -[DLWDoqSocket notifyDidReceiveBuffer:length:ctx:](
        DLWDoqSocket *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4,
        doq_request_s *a5)
{
  unsigned __int64 v6; // x20
  int var2; // w9
  unsigned int v10; // w8
  int var3; // w9
  size_t v12; // x0
  __int64 var4; // x9
  size_t v14; // x23
  __int64 v15; // x3
  __int64 v16; // x8
  NSData *v17; // x24

  if ( a4 )
  {
    v6 = a4;
    while ( 1 )
    {
      var2 = a5->var2;
      if ( var2 == 2 )
        break;
      v10 = *(unsigned __int8 *)a3;
      if ( var2 == 1 )
      {
        a5->var2 = 2;
        var3 = a5->var3;
        v12 = var3 | v10;
        a5->var3 = var3 | v10;
        if ( (_DWORD)v12 )
          *(_QWORD *)(&a5->var5 + 1) = malloc(v12);
        else
          a5->var2 = 0;
        goto LABEL_20;
      }
      if ( var2 )
      {
LABEL_17:
        if ( !v6 )
          return;
      }
      else
      {
        a5->var2 = 1;
        *(_DWORD *)&a5->var3 = (unsigned __int16)((_WORD)v10 << 8);
LABEL_20:
        ++a3;
        if ( !--v6 )
          return;
      }
    }
    var4 = a5->var4;
    if ( (unsigned __int64)a5->var3 - var4 >= v6 )
      v14 = v6;
    else
      v14 = a5->var3 - var4;
    memcpy((void *)(*(_QWORD *)(&a5->var5 + 1) + var4), a3, v14);
    v15 = a5->var3;
    v16 = a5->var4;
    if ( v14 + v16 == v15 )
    {
      a5->var2 = 0;
      if ( a5->var5 )
      {
        **(_WORD **)(&a5->var5 + 1) = a5->var5;
        v15 = a5->var3;
      }
      v17 = objc_retainAutoreleasedReturnValue(
              +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
                &OBJC_CLASS___NSData,
                "dataWithBytesNoCopy:length:freeWhenDone:",
                *(_QWORD *)(&a5->var5 + 1),
                v15,
                1));
      *(_QWORD *)(&a5->var5 + 1) = 0;
      -[DLWDoqSocket notifyDidReceiveData:](self, "notifyDidReceiveData:", v17);
      objc_release(v17);
      LOWORD(v16) = a5->var4;
    }
    a5->var4 = v16 + v14;
    a3 += v14;
    v6 -= v14;
    goto LABEL_17;
  }
}