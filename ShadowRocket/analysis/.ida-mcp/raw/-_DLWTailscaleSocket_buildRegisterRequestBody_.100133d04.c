// -[DLWTailscaleSocket buildRegisterRequestBody] @ 0x100133d04
id __cdecl -[DLWTailscaleSocket buildRegisterRequestBody](DLWTailscaleSocket *self, SEL a2)
{
  NSString *v2; // x22
  NSString *v4; // x20
  const char *v5; // x0
  const char *v6; // x21
  const char *v7; // x0
  unsigned __int8 *pendingNodePublic; // x8
  unsigned __int8 *registerOldNodePublic; // x9
  NSData *v10; // x0
  _QWORD v12[8]; // [xsp+8h] [xbp-78h] BYREF
  char v13; // [xsp+48h] [xbp-38h]
  int v14; // [xsp+4Ch] [xbp-34h]

  v12[0] = 0;
  v12[1] = 0;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket authKey](self, "authKey"));
  v5 = -[NSString length](v4, "length");
  v6 = v5;
  if ( v5 )
  {
    v2 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket authKey](self, "authKey"));
    v5 = -[NSString UTF8String](objc_retainAutorelease(v2), "UTF8String");
  }
  v12[2] = v5;
  v12[3] = "1.86.0";
  v7 = -[NSString length](self->_registerFollowupURL, "length");
  if ( v7 )
    v7 = -[NSString UTF8String](self->_registerFollowupURL, "UTF8String");
  v12[4] = v7;
  if ( self->_nodeKeyRotationPending )
  {
    pendingNodePublic = self->_pendingNodePublic;
    registerOldNodePublic = self->_registerOldNodePublic;
  }
  else
  {
    pendingNodePublic = 0;
    registerOldNodePublic = 0;
  }
  v12[5] = pendingNodePublic;
  v12[6] = registerOldNodePublic;
  v12[7] = 0;
  v13 = 1;
  v14 = 121;
  if ( v6 )
    objc_release(v2);
  objc_release(v4);
  v10 = (NSData *)control_build_register_request_json(v12, &self->_keys);
  if ( v10 )
    v10 = objc_retainAutoreleasedReturnValue(
            +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
              &OBJC_CLASS___NSData,
              "dataWithBytesNoCopy:length:freeWhenDone:",
              v10,
              strlen((const char *)v10),
              1));
  return objc_autoreleaseReturnValue(v10);
}
