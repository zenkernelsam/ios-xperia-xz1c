// -[DLWJQManager initWithPattern:] @ 0x1001d6354
DLWJQManager *__cdecl -[DLWJQManager initWithPattern:](DLWJQManager *self, SEL a2, id a3)
{
  id v5; // x19
  DLWJQManager *v6; // x20
  jq_state *jq; // x21
  DLWJQManager *v8; // x21
  objc_super v10; // [xsp+0h] [xbp-30h] BYREF

  v5 = objc_retain(a3);
  v10.receiver = self;
  v10.super_class = (Class)&OBJC_CLASS___DLWJQManager;
  v6 = -[DLWJQManager init](&v10, "init");
  if ( v6 )
  {
    v6->_jq = (jq_state *)jq_init();
    objc_storeStrong((id *)&v6->_pattern, a3);
    jq = v6->_jq;
    if ( !jq || !(unsigned int)jq_compile(jq, objc_msgSend(objc_retainAutorelease(v5), "UTF8String")) )
    {
      -[DLWJQManager cleanup](v6, "cleanup");
      v8 = 0;
      goto LABEL_7;
    }
    jq_set_error_cb(v6->_jq, sub_1001D627C, v6);
  }
  v8 = objc_retain(v6);
LABEL_7:
  objc_release(v5);
  objc_release(v6);
  return v8;
}
