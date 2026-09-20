// -[GCDAsyncSocket bindSocket:family:toInterface:error:] @ 0x1002148b0
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[GCDAsyncSocket bindSocket:family:toInterface:error:](
        GCDAsyncSocket *self,
        SEL a2,
        int a3,
        int a4,
        unsigned int a5,
        id *a6)
{
  __int64 v8; // x0
  int v9; // w20

  v8 = +[GCDAsyncSocket bindSocket:family:toInterface:](
         &OBJC_CLASS___GCDAsyncSocket,
         "bindSocket:family:toInterface:",
         *(_QWORD *)&a3,
         *(_QWORD *)&a4,
         *(_QWORD *)&a5);
  v9 = v8;
  if ( a6 && (_DWORD)v8 )
    *a6 = objc_autorelease(
            objc_retainAutoreleasedReturnValue(
              -[GCDAsyncSocket errorWithErrno:reason:](
                self,
                "errorWithErrno:reason:",
                v8,
                CFSTR("Error in bind() function"))));
  return v9 == 0;
}
