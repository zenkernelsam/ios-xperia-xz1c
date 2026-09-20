// -[DLWSudokuSession closeWithReason:] @ 0x100116808 size=0x12c
void __cdecl -[DLWSudokuSession closeWithReason:](DLWSudokuSession *self, SEL a2, id a3)
{
  __CFString *v4; // x19
  const __CFString *v5; // x8
  NSDictionary *v6; // x22
  NSError *v7; // x21
  DLWMuxSessionDelegate *v8; // x22
  NSErrorUserInfoKey v9; // [xsp+8h] [xbp-38h] BYREF
  const __CFString *v10; // [xsp+10h] [xbp-30h] BYREF

  v4 = (__CFString *)objc_retain(a3);
  if ( !-[DLWSudokuSession closed](self, "closed") )
  {
    -[DLWSudokuSession setClosed:](self, "setClosed:", 1);
    if ( v4 )
      v5 = v4;
    else
      v5 = CFSTR("sudoku session failed");
    v9 = NSLocalizedDescriptionKey;
    v10 = v5;
    v6 = objc_retainAutoreleasedReturnValue(
           +[NSDictionary dictionaryWithObjects:forKeys:count:](
             &OBJC_CLASS___NSDictionary,
             "dictionaryWithObjects:forKeys:count:",
             &v10,
             &v9,
             1));
    v7 = objc_retainAutoreleasedReturnValue(
           +[NSError errorWithDomain:code:userInfo:](
             &OBJC_CLASS___NSError,
             "errorWithDomain:code:userInfo:",
             CFSTR("DLWSudokuSessionError"),
             1,
             v6));
    objc_release(v6);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
    -[DLWMuxSessionDelegate muxSessionDidDisconnect:withError:](v8, "muxSessionDidDisconnect:withError:", self, v7);
    objc_release(v8);
    objc_release(v7);
  }
  objc_release(v4);
}