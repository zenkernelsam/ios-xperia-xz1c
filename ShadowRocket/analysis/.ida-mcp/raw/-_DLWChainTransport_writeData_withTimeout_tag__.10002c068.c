// -[DLWChainTransport writeData:withTimeout:tag:] @ 0x10002c068
void __cdecl -[DLWChainTransport writeData:withTimeout:tag:](
        DLWChainTransport *self,
        SEL a2,
        id a3,
        double a4,
        signed __int64 a5)
{
  id v8; // x20
  id v9; // x21

  v8 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport wrapData:](self, "wrapData:", a3));
  if ( objc_msgSend(v8, "length") )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport socket](self, "socket"));
    objc_msgSend(v9, "writeData:withTimeout:tag:", v8, a5, a4);
    objc_release(v9);
  }
  objc_release(v8);
}
