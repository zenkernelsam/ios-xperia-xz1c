// sub_10017D500 @ 0x10017d500
id __fastcall sub_10017D500(id result, __int64 a2)
{
  if ( result )
    return objc_msgSend(result, "tcpClientError:", a2);
  return result;
}
