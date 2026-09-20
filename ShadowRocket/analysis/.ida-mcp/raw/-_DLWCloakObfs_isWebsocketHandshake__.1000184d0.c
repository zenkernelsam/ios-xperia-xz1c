// -[DLWCloakObfs isWebsocketHandshake:] @ 0x1000184d0 size=0x6c
bool __cdecl -[DLWCloakObfs isWebsocketHandshake:](DLWCloakObfs *self, SEL a2, id a3)
{
  id v3; // x19
  char *v4; // x20
  char *v5; // x0
  bool v6; // w20

  v3 = objc_retain(a3);
  v4 = (char *)objc_msgSend(objc_retainAutorelease(v3), "bytes");
  v5 = strstr(v4, "\r\n\r\n");
  if ( v5 )
    v6 = objc_msgSend(v3, "length") == (void *)(v5 - v4 + 66);
  else
    v6 = 0;
  objc_release(v3);
  return v6;
}