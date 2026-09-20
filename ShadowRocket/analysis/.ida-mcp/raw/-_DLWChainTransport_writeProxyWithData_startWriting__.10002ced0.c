// -[DLWChainTransport writeProxyWithData:startWriting:] @ 0x10002ced0
void __cdecl -[DLWChainTransport writeProxyWithData:startWriting:](DLWChainTransport *self, SEL a2, id a3, bool a4)
{
  id v5; // x19
  id v6; // x20

  v5 = objc_retain(a3);
  if ( -[DLWChainTransport isActive](self, "isActive") && objc_msgSend(v5, "length") )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport socket](self, "socket"));
    objc_msgSend(v6, "writeData:withTimeout:tag:", v5, 0x8000000000000000LL, -1.0);
    objc_release(v6);
  }
  objc_release(v5);
}
