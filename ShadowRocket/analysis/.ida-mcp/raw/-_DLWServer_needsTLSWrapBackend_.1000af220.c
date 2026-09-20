// -[DLWServer needsTLSWrapBackend] @ 0x1000af220
bool __cdecl -[DLWServer needsTLSWrapBackend](DLWServer *self, SEL a2)
{
  NSString *v3; // x20
  unsigned int v4; // w21
  id v5; // x20
  bool v6; // w19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  v4 = -[NSString isEqualToString:](v3, "isEqualToString:", CFSTR("VLESS"));
  objc_release(v3);
  if ( !v4 )
    return -[DLWServer supportsSelfTLS](self, "supportsSelfTLS");
  if ( !-[DLWServer tls](self, "tls") )
    return 0;
  if ( !-[DLWServer xtls](self, "xtls") )
    return 1;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServer encryption](self, "encryption"));
  v6 = objc_msgSend(v5, "length") != 0;
  objc_release(v5);
  return v6;
}
