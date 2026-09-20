// -[DLWChainTransport wrapData:] @ 0x10002bf94
id __cdecl -[DLWChainTransport wrapData:](DLWChainTransport *self, SEL a2, id a3)
{
  id v4; // x19
  DLWBackend *v5; // x0
  DLWBackend *v6; // x21
  DLWBackend *v7; // x22
  char v8; // w23
  DLWBackend *v9; // x21
  id v10; // x20

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport backend](self, "backend"));
  if ( v5
    && (v6 = v5,
        v7 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport backend](self, "backend")),
        v8 = objc_opt_respondsToSelector(v7, "backendWriteData:"),
        objc_release(v7),
        objc_release(v6),
        (v8 & 1) != 0) )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport backend](self, "backend"));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendWriteData:](v9, "backendWriteData:", v4));
    objc_release(v9);
  }
  else
  {
    v10 = objc_retain(v4);
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v10);
}
