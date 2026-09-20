// -[DLWPolicyFeedback initWithResult:] @ 0x1000a0f9c
DLWPolicyFeedback *__cdecl -[DLWPolicyFeedback initWithResult:](DLWPolicyFeedback *self, SEL a2, id a3)
{
  id v4; // x19
  DLWPolicyFeedback *v5; // x20
  DLWServer *v6; // x0
  DLWServer *server; // x8
  id v8; // x0
  id group; // x8
  objc_super v11; // [xsp+0h] [xbp-20h] BYREF

  v4 = objc_retain(a3);
  v11.receiver = self;
  v11.super_class = (Class)&OBJC_CLASS___DLWPolicyFeedback;
  v5 = -[DLWPolicyFeedback init](&v11, "init");
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "server"));
    server = v5->_server;
    v5->_server = v6;
    objc_release(server);
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "group"));
    group = v5->_group;
    v5->_group = v8;
    objc_release(group);
  }
  objc_release(v4);
  return v5;
}
