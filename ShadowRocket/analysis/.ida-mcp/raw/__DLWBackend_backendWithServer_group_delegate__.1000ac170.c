// +[DLWBackend backendWithServer:group:delegate:] @ 0x1000ac170 size=0x130
id __cdecl +[DLWBackend backendWithServer:group:delegate:](id a1, SEL a2, id a3, id a4, id a5)
{
  id v8; // x19
  id v9; // x23
  id v10; // x21
  DLWChainBackend *v11; // x20
  DLWChainBackend *v12; // x22
  DLWChainBackend *v13; // x22
  DLWPolicyFeedback *v14; // x22

  v8 = objc_retain(a3);
  v9 = objc_retain(a5);
  v10 = objc_retain(a4);
  v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "backendWithServer:delegate:", v8, v9));
  LODWORD(a1) = (unsigned int)objc_msgSend(v9, "isPreTLSBackendRequired");
  objc_release(v9);
  if ( (_DWORD)a1 )
  {
    v12 = -[DLWChainBackend initWithPreTLSWrapBackend:](
            objc_alloc(&OBJC_CLASS___DLWChainBackend),
            "initWithPreTLSWrapBackend:",
            v11);
    objc_release(v11);
    v11 = v12;
  }
  if ( (unsigned int)objc_msgSend(v8, "needsTLSWrapBackend") && (unsigned int)objc_msgSend(v8, "supportsPluginMux") )
  {
    v13 = -[DLWChainBackend initWithNextTLSWrapBackend:](
            objc_alloc(&OBJC_CLASS___DLWChainBackend),
            "initWithNextTLSWrapBackend:",
            v11);
    objc_release(v11);
    v11 = v13;
  }
  v14 = -[DLWPolicyFeedback initWithServer:group:](
          objc_alloc(&OBJC_CLASS___DLWPolicyFeedback),
          "initWithServer:group:",
          v8,
          v10);
  objc_release(v10);
  -[DLWBackend setPolicyFeedback:](v11, "setPolicyFeedback:", v14);
  objc_release(v14);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v11);
}