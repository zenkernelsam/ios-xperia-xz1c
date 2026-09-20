// -[GCDAsyncSocket createSocket:connectInterface:errPtr:] @ 0x10021491c
// local variable allocation has failed, the output may be wrong!
int __cdecl -[GCDAsyncSocket createSocket:connectInterface:errPtr:](
        GCDAsyncSocket *self,
        SEL a2,
        int a3,
        unsigned int a4,
        id *a5)
{
  __int64 v6; // x22
  __int64 v7; // x23
  __int64 v9; // x0
  __int64 v10; // x19
  int v12; // [xsp+Ch] [xbp-34h] BYREF

  v6 = *(_QWORD *)&a4;
  v7 = *(_QWORD *)&a3;
  v9 = socket(a3, 1, 0);
  if ( (_DWORD)v9 == -1 )
  {
    if ( a5 )
      *a5 = objc_autorelease(
              objc_retainAutoreleasedReturnValue(
                -[GCDAsyncSocket errorWithErrno:reason:](
                  self,
                  "errorWithErrno:reason:",
                  (unsigned int)*__error(),
                  CFSTR("Error in socket() function"))));
    goto LABEL_8;
  }
  v10 = v9;
  if ( (_DWORD)v6
    && !-[GCDAsyncSocket bindSocket:family:toInterface:error:](
          self,
          "bindSocket:family:toInterface:error:",
          v9,
          v7,
          v6,
          a5) )
  {
    -[GCDAsyncSocket closeSocket:](self, "closeSocket:", v10);
LABEL_8:
    LODWORD(v10) = -1;
    return v10;
  }
  v12 = 1;
  setsockopt(v10, 0xFFFF, 4130, &v12, 4u);
  return v10;
}
