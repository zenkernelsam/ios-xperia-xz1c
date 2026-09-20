// -[DLWPolicyFeedback initWithServer:group:] @ 0x1000a103c
DLWPolicyFeedback *__cdecl -[DLWPolicyFeedback initWithServer:group:](DLWPolicyFeedback *self, SEL a2, id a3, id a4)
{
  id v7; // x19
  id v8; // x22
  DLWPolicyFeedback *v9; // x0
  DLWPolicyFeedback *v10; // x23
  objc_super v12; // [xsp+0h] [xbp-40h] BYREF

  v7 = objc_retain(a3);
  v8 = objc_retain(a4);
  v12.receiver = self;
  v12.super_class = (Class)&OBJC_CLASS___DLWPolicyFeedback;
  v9 = -[DLWPolicyFeedback init](&v12, "init");
  v10 = v9;
  if ( v9 )
  {
    objc_storeStrong((id *)&v9->_server, a3);
    objc_storeStrong(&v10->_group, a4);
  }
  objc_release(v8);
  objc_release(v7);
  return v10;
}
