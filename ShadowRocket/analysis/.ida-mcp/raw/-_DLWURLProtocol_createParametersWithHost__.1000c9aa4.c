// -[DLWURLProtocol createParametersWithHost:] @ 0x1000c9aa4
id __cdecl -[DLWURLProtocol createParametersWithHost:](DLWURLProtocol *self, SEL a2, id a3)
{
  id v4; // x19
  nw_parameters_t secure_tcp; // x20
  _QWORD configure_tls[4]; // [xsp+8h] [xbp-38h] BYREF
  id v8; // [xsp+28h] [xbp-18h]

  v4 = objc_retain(a3);
  if ( -[DLWURLProtocol isHTTPS](self, "isHTTPS") )
  {
    configure_tls[0] = _NSConcreteStackBlock;
    configure_tls[1] = 3254779904LL;
    configure_tls[2] = sub_1000C9B68;
    configure_tls[3] = &unk_10071AD40;
    v8 = objc_retain(v4);
    secure_tcp = nw_parameters_create_secure_tcp(configure_tls, _nw_parameters_configure_protocol_default_configuration);
    objc_release(v8);
  }
  else
  {
    secure_tcp = nw_parameters_create_secure_tcp(
                   _nw_parameters_configure_protocol_disable,
                   _nw_parameters_configure_protocol_default_configuration);
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(secure_tcp);
}
