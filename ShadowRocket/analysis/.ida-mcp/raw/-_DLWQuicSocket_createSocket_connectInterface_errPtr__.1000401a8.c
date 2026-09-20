// -[DLWQuicSocket createSocket:connectInterface:errPtr:] @ 0x1000401a8
// local variable allocation has failed, the output may be wrong!
int __cdecl -[DLWQuicSocket createSocket:connectInterface:errPtr:](
        DLWQuicSocket *self,
        SEL a2,
        int a3,
        unsigned int a4,
        id *a5)
{
  __int64 v6; // x22
  __int64 v8; // x0
  __int64 v9; // x20
  const __CFString *v10; // x22
  int v12; // [xsp+Ch] [xbp-24h] BYREF

  v6 = *(_QWORD *)&a4;
  v8 = socket(a3, 2, 0);
  if ( (_DWORD)v8 == -1 )
  {
    if ( a5 )
      *a5 = objc_autorelease(
              objc_retainAutoreleasedReturnValue(
                -[DLWQuicSocket errorWithErrno:reason:](
                  self,
                  "errorWithErrno:reason:",
                  (unsigned int)*__error(),
                  CFSTR("Error in socket() function"))));
    goto LABEL_13;
  }
  v9 = v8;
  if ( !-[DLWQuicSocket bindSocket:toInterface:error:](self, "bindSocket:toInterface:error:", v8, v6, a5) )
    goto LABEL_12;
  v12 = 1;
  if ( setsockopt(v9, 0xFFFF, 4130, &v12, 4u) == -1 )
  {
    if ( a5 )
    {
      v10 = CFSTR("Error in setsockopt SO_NOSIGPIPE");
      goto LABEL_11;
    }
LABEL_12:
    -[DLWQuicSocket closeSocket:](self, "closeSocket:", v9);
LABEL_13:
    LODWORD(v9) = -1;
    return v9;
  }
  if ( fcntl(v9, 4, 4) == -1 )
  {
    if ( a5 )
    {
      v10 = CFSTR("Error in fcntl O_NONBLOCK");
LABEL_11:
      *a5 = objc_autorelease(objc_retainAutoreleasedReturnValue(-[DLWQuicSocket errorWithErrno:reason:](self, "errorWithErrno:reason:", (unsigned int)*__error(), v10)));
      goto LABEL_12;
    }
    goto LABEL_12;
  }
  return v9;
}
