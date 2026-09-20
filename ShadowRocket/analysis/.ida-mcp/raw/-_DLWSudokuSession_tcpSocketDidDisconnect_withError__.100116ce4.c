// -[DLWSudokuSession tcpSocketDidDisconnect:withError:] @ 0x100116ce4 size=0x74
void __cdecl -[DLWSudokuSession tcpSocketDidDisconnect:withError:](DLWSudokuSession *self, SEL a2, id a3, id a4)
{
  id v5; // x19
  DLWMuxSessionDelegate *v6; // x21

  v5 = objc_retain(a4);
  if ( !-[DLWSudokuSession closed](self, "closed") )
  {
    -[DLWSudokuSession setClosed:](self, "setClosed:", 1);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
    -[DLWMuxSessionDelegate muxSessionDidDisconnect:withError:](v6, "muxSessionDidDisconnect:withError:", self, v5);
    objc_release(v6);
  }
  objc_release(v5);
}