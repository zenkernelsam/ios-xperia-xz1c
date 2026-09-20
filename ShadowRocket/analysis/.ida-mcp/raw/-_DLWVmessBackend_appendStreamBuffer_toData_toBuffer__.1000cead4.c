// -[DLWVmessBackend appendStreamBuffer:toData:toBuffer:] @ 0x1000cead4 size=0xcc
bool __cdecl -[DLWVmessBackend appendStreamBuffer:toData:toBuffer:](
        DLWVmessBackend *self,
        SEL a2,
        const $093E5D1A38DEC3850E29D245A0AB4B39 *a3,
        id *a4,
        wa_buf_s *a5)
{
  void *v9; // x0
  id v10; // x8
  unsigned __int64 v11; // x22
  unsigned __int64 *p_var1; // x23

  if ( a3 )
  {
    if ( a3->var2 && ((unsigned __int64)a4 | (unsigned __int64)a5) != 0 )
    {
      if ( a4 && !*a4 )
      {
        v9 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSMutableData), "initWithCapacity:", a3->var2);
        v10 = *a4;
        *a4 = v9;
        objc_release(v10);
      }
      if ( a3->var1 )
      {
        v11 = 0;
        p_var1 = &a3->var0[0].var1;
        do
        {
          if ( *p_var1 )
          {
            if ( a4 )
              objc_msgSend(*a4, "appendBytes:length:", *(p_var1 - 1));
            if ( a5 )
              sub_1000C15A0(a5, *(p_var1 - 1), *p_var1);
          }
          ++v11;
          p_var1 += 2;
        }
        while ( v11 < a3->var1 );
      }
    }
  }
  return 1;
}