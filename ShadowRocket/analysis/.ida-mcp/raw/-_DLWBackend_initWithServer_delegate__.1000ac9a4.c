// -[DLWBackend initWithServer:delegate:] @ 0x1000ac9a4 size=0xe8
DLWBackend *__cdecl -[DLWBackend initWithServer:delegate:](DLWBackend *self, SEL a2, id a3, id a4)
{
  id v7; // x19
  id v8; // x20
  __int64 v9; // x1
  DLWBackend *v10; // x21
  __int64 v11; // x0
  DLWBackendAddress *endpoint; // x8
  DLWPolicyFeedback *v13; // x0
  DLWPolicyFeedback *policyFeedback; // x8
  objc_super v16; // [xsp+0h] [xbp-40h] BYREF

  v7 = objc_retain(a3);
  v8 = objc_retain(a4);
  v16.receiver = self;
  v16.super_class = (Class)&OBJC_CLASS___DLWBackend;
  v10 = -[DLWBackend init](&v16, "init");
  if ( v10 )
  {
    v11 = objc_opt_new(&OBJC_CLASS___DLWBackendAddress, v9);
    endpoint = v10->_endpoint;
    v10->_endpoint = (DLWBackendAddress *)v11;
    objc_release(endpoint);
    objc_storeStrong((id *)&v10->_server, a3);
    objc_storeStrong((id *)&v10->_delegate, a4);
    v13 = -[DLWPolicyFeedback initWithServer:group:](
            objc_alloc(&OBJC_CLASS___DLWPolicyFeedback),
            "initWithServer:group:",
            v7,
            0);
    policyFeedback = v10->_policyFeedback;
    v10->_policyFeedback = v13;
    objc_release(policyFeedback);
  }
  objc_release(v8);
  objc_release(v7);
  return v10;
}