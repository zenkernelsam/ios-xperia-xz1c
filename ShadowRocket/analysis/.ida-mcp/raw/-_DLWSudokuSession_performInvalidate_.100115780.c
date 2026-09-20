// -[DLWSudokuSession performInvalidate] @ 0x100115780 size=0x16c
void __cdecl -[DLWSudokuSession performInvalidate](DLWSudokuSession *self, SEL a2)
{
  DLWDispatchTimer *v3; // x20
  DLWSudokuBackend *v4; // x20
  DLWChainSocket *v5; // x20
  DLWChainSocket *v6; // x20
  NSMutableIndexSet *v7; // x20
  NSMutableIndexSet *v8; // x20
  NSMutableArray *v9; // x19
  objc_super v10; // [xsp+0h] [xbp-20h] BYREF

  v10.receiver = self;
  v10.super_class = (Class)&OBJC_CLASS___DLWSudokuSession;
  -[DLWMuxSession performInvalidate](&v10, "performInvalidate");
  -[DLWSudokuSession setClosed:](self, "setClosed:", 1);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession keepaliveTimer](self, "keepaliveTimer"));
  -[DLWDispatchTimer stop](v3, "stop");
  objc_release(v3);
  -[DLWSudokuSession setKeepaliveTimer:](self, "setKeepaliveTimer:", 0);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession backend](self, "backend"));
  -[DLWBackend setDelegate:](v4, "setDelegate:", 0);
  objc_release(v4);
  -[DLWSudokuSession setBackend:](self, "setBackend:", 0);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession socket](self, "socket"));
  objc_release(v5);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession socket](self, "socket"));
    -[DLWSudokuSession setSocket:](self, "setSocket:", 0);
    -[DLWChainSocket setDelegate:](v6, "setDelegate:", 0);
    -[DLWChainSocket teardown](v6, "teardown");
    objc_release(v6);
  }
  -[DLWSudokuSession setMuxIncoming:](self, "setMuxIncoming:", 0);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession openedStreamIds](self, "openedStreamIds"));
  -[NSMutableIndexSet removeAllIndexes](v7, "removeAllIndexes");
  objc_release(v7);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession closingStreamIds](self, "closingStreamIds"));
  -[NSMutableIndexSet removeAllIndexes](v8, "removeAllIndexes");
  objc_release(v8);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession pendingWrites](self, "pendingWrites"));
  -[NSMutableArray removeAllObjects](v9, "removeAllObjects");
  objc_release(v9);
}