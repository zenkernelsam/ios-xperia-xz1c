// -[GCDAsyncSocket cipherNameForNumber:] @ 0x100216694
const char *__cdecl -[GCDAsyncSocket cipherNameForNumber:](GCDAsyncSocket *self, SEL a2, unsigned __int16 a3)
{
  const char *result; // x0

  if ( (int)a3 > 4865 )
  {
    if ( (int)a3 <= 49152 )
    {
      if ( (int)a3 > 4867 )
      {
        if ( a3 == 4868 )
        {
          return "TLS_AES_128_CCM_SHA256";
        }
        else if ( a3 == 4869 )
        {
          return "TLS_AES_128_CCM_8_SHA256";
        }
        else
        {
          return "TLS_NULL_WITH_NULL_NULL";
        }
      }
      else if ( a3 == 4866 )
      {
        return "TLS_AES_256_GCM_SHA384";
      }
      else
      {
        return "TLS_CHACHA20_POLY1305_SHA256";
      }
    }
    else
    {
      switch ( a3 )
      {
        case 0xC001u:
          return "TLS_ECDH_ECDSA_WITH_NULL_SHA";
        case 0xC002u:
          return "TLS_ECDH_ECDSA_WITH_RC4_128_SHA";
        case 0xC003u:
          return "TLS_ECDH_ECDSA_WITH_3DES_EDE_CBC_SHA";
        case 0xC004u:
          return "TLS_ECDH_ECDSA_WITH_AES_128_CBC_SHA";
        case 0xC005u:
          return "TLS_ECDH_ECDSA_WITH_AES_256_CBC_SHA";
        case 0xC006u:
          return "TLS_ECDHE_ECDSA_WITH_NULL_SHA";
        case 0xC007u:
          return "TLS_ECDHE_ECDSA_WITH_RC4_128_SHA";
        case 0xC008u:
          return "TLS_ECDHE_ECDSA_WITH_3DES_EDE_CBC_SHA";
        case 0xC009u:
          return "TLS_ECDHE_ECDSA_WITH_AES_128_CBC_SHA";
        case 0xC00Au:
          return "TLS_ECDHE_ECDSA_WITH_AES_256_CBC_SHA";
        case 0xC00Bu:
          return "TLS_ECDH_RSA_WITH_NULL_SHA";
        case 0xC00Cu:
          return "TLS_ECDH_RSA_WITH_RC4_128_SHA";
        case 0xC00Du:
          return "TLS_ECDH_RSA_WITH_3DES_EDE_CBC_SHA";
        case 0xC00Eu:
          return "TLS_ECDH_RSA_WITH_AES_128_CBC_SHA";
        case 0xC00Fu:
          return "TLS_ECDH_RSA_WITH_AES_256_CBC_SHA";
        case 0xC010u:
          return "TLS_ECDHE_RSA_WITH_NULL_SHA";
        case 0xC011u:
          return "TLS_ECDHE_RSA_WITH_RC4_128_SHA";
        case 0xC012u:
          return "TLS_ECDHE_RSA_WITH_3DES_EDE_CBC_SHA";
        case 0xC013u:
          return "TLS_ECDHE_RSA_WITH_AES_128_CBC_SHA";
        case 0xC014u:
          return "TLS_ECDHE_RSA_WITH_AES_256_CBC_SHA";
        case 0xC015u:
          return "TLS_ECDH_anon_WITH_NULL_SHA";
        case 0xC016u:
          return "TLS_ECDH_anon_WITH_RC4_128_SHA";
        case 0xC017u:
          return "TLS_ECDH_anon_WITH_3DES_EDE_CBC_SHA";
        case 0xC018u:
          return "TLS_ECDH_anon_WITH_AES_128_CBC_SHA";
        case 0xC019u:
          return "TLS_ECDH_anon_WITH_AES_256_CBC_SHA";
        case 0xC01Au:
        case 0xC01Bu:
        case 0xC01Cu:
        case 0xC01Du:
        case 0xC01Eu:
        case 0xC01Fu:
        case 0xC020u:
        case 0xC021u:
        case 0xC022u:
          return "TLS_NULL_WITH_NULL_NULL";
        case 0xC023u:
          return "TLS_ECDHE_ECDSA_WITH_AES_128_CBC_SHA256";
        case 0xC024u:
          return "TLS_ECDHE_ECDSA_WITH_AES_256_CBC_SHA384";
        case 0xC025u:
          return "TLS_ECDH_ECDSA_WITH_AES_128_CBC_SHA256";
        case 0xC026u:
          return "TLS_ECDH_ECDSA_WITH_AES_256_CBC_SHA384";
        case 0xC027u:
          return "TLS_ECDHE_RSA_WITH_AES_128_CBC_SHA256";
        case 0xC028u:
          return "TLS_ECDHE_RSA_WITH_AES_256_CBC_SHA384";
        case 0xC029u:
          return "TLS_ECDH_RSA_WITH_AES_128_CBC_SHA256";
        case 0xC02Au:
          return "TLS_ECDH_RSA_WITH_AES_256_CBC_SHA384";
        case 0xC02Bu:
          return "TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256";
        case 0xC02Cu:
          return "TLS_ECDHE_ECDSA_WITH_AES_256_GCM_SHA384";
        case 0xC02Du:
          return "TLS_ECDH_ECDSA_WITH_AES_128_GCM_SHA256";
        case 0xC02Eu:
          return "TLS_ECDH_ECDSA_WITH_AES_256_GCM_SHA384";
        case 0xC02Fu:
          return "TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256";
        case 0xC030u:
          return "TLS_ECDHE_RSA_WITH_AES_256_GCM_SHA384";
        case 0xC031u:
          return "TLS_ECDH_RSA_WITH_AES_128_GCM_SHA256";
        case 0xC032u:
          return "TLS_ECDH_RSA_WITH_AES_256_GCM_SHA384";
        default:
          if ( a3 == 52392 )
          {
            result = "TLS_ECDHE_RSA_WITH_CHACHA20_POLY1305_SHA256";
          }
          else
          {
            if ( a3 != 52393 )
              return "TLS_NULL_WITH_NULL_NULL";
            result = "TLS_ECDHE_ECDSA_WITH_CHACHA20_POLY1305_SHA256";
          }
          break;
      }
    }
  }
  else
  {
    result = "TLS_RSA_WITH_AES_128_CBC_SHA";
    switch ( a3 )
    {
      case 1u:
        result = "TLS_RSA_WITH_NULL_MD5";
        break;
      case 2u:
        result = "TLS_RSA_WITH_NULL_SHA";
        break;
      case 3u:
      case 6u:
      case 7u:
      case 8u:
      case 9u:
      case 0xBu:
      case 0xCu:
      case 0xEu:
      case 0xFu:
      case 0x11u:
      case 0x12u:
      case 0x14u:
      case 0x15u:
      case 0x17u:
      case 0x19u:
      case 0x1Au:
      case 0x1Cu:
      case 0x1Du:
      case 0x1Eu:
      case 0x1Fu:
      case 0x20u:
      case 0x21u:
      case 0x22u:
      case 0x23u:
      case 0x24u:
      case 0x25u:
      case 0x26u:
      case 0x27u:
      case 0x28u:
      case 0x29u:
      case 0x2Au:
      case 0x2Bu:
      case 0x2Cu:
      case 0x41u:
      case 0x42u:
      case 0x43u:
      case 0x44u:
      case 0x45u:
      case 0x46u:
      case 0x47u:
      case 0x48u:
      case 0x49u:
      case 0x4Au:
      case 0x4Bu:
      case 0x4Cu:
      case 0x4Du:
      case 0x4Eu:
      case 0x4Fu:
      case 0x50u:
      case 0x51u:
      case 0x52u:
      case 0x53u:
      case 0x54u:
      case 0x55u:
      case 0x56u:
      case 0x57u:
      case 0x58u:
      case 0x59u:
      case 0x5Au:
      case 0x5Bu:
      case 0x5Cu:
      case 0x5Du:
      case 0x5Eu:
      case 0x5Fu:
      case 0x60u:
      case 0x61u:
      case 0x62u:
      case 0x63u:
      case 0x64u:
      case 0x65u:
      case 0x66u:
      case 0x6Eu:
      case 0x6Fu:
      case 0x70u:
      case 0x71u:
      case 0x72u:
      case 0x73u:
      case 0x74u:
      case 0x75u:
      case 0x76u:
      case 0x77u:
      case 0x78u:
      case 0x79u:
      case 0x7Au:
      case 0x7Bu:
      case 0x7Cu:
      case 0x7Du:
      case 0x7Eu:
      case 0x7Fu:
      case 0x80u:
      case 0x81u:
      case 0x82u:
      case 0x83u:
      case 0x84u:
      case 0x85u:
      case 0x86u:
      case 0x87u:
      case 0x88u:
      case 0x89u:
      case 0x8Au:
      case 0x96u:
      case 0x97u:
      case 0x98u:
      case 0x99u:
      case 0x9Au:
      case 0x9Bu:
      case 0xA8u:
        return "TLS_NULL_WITH_NULL_NULL";
      case 4u:
        result = "TLS_RSA_WITH_RC4_128_MD5";
        break;
      case 5u:
        result = "TLS_RSA_WITH_RC4_128_SHA";
        break;
      case 0xAu:
        result = "TLS_RSA_WITH_3DES_EDE_CBC_SHA";
        break;
      case 0xDu:
        result = "TLS_DH_DSS_WITH_3DES_EDE_CBC_SHA";
        break;
      case 0x10u:
        result = "TLS_DH_RSA_WITH_3DES_EDE_CBC_SHA";
        break;
      case 0x13u:
        result = "TLS_DHE_DSS_WITH_3DES_EDE_CBC_SHA";
        break;
      case 0x16u:
        result = "TLS_DHE_RSA_WITH_3DES_EDE_CBC_SHA";
        break;
      case 0x18u:
        result = "TLS_DH_anon_WITH_RC4_128_MD5";
        break;
      case 0x1Bu:
        result = "TLS_DH_anon_WITH_3DES_EDE_CBC_SHA";
        break;
      case 0x2Du:
        result = "TLS_DHE_PSK_WITH_NULL_SHA";
        break;
      case 0x2Eu:
        result = "TLS_RSA_PSK_WITH_NULL_SHA";
        break;
      case 0x2Fu:
        return result;
      case 0x30u:
        result = "TLS_DH_DSS_WITH_AES_128_CBC_SHA";
        break;
      case 0x31u:
        result = "TLS_DH_RSA_WITH_AES_128_CBC_SHA";
        break;
      case 0x32u:
        result = "TLS_DHE_DSS_WITH_AES_128_CBC_SHA";
        break;
      case 0x33u:
        result = "TLS_DHE_RSA_WITH_AES_128_CBC_SHA";
        break;
      case 0x34u:
        result = "TLS_DH_anon_WITH_AES_128_CBC_SHA";
        break;
      case 0x35u:
        result = "TLS_RSA_WITH_AES_256_CBC_SHA";
        break;
      case 0x36u:
        result = "TLS_DH_DSS_WITH_AES_256_CBC_SHA";
        break;
      case 0x37u:
        result = "TLS_DH_RSA_WITH_AES_256_CBC_SHA";
        break;
      case 0x38u:
        result = "TLS_DHE_DSS_WITH_AES_256_CBC_SHA";
        break;
      case 0x39u:
        result = "TLS_DHE_RSA_WITH_AES_256_CBC_SHA";
        break;
      case 0x3Au:
        result = "TLS_DH_anon_WITH_AES_256_CBC_SHA";
        break;
      case 0x3Bu:
        result = "TLS_RSA_WITH_NULL_SHA256";
        break;
      case 0x3Cu:
        result = "TLS_RSA_WITH_AES_128_CBC_SHA256";
        break;
      case 0x3Du:
        result = "TLS_RSA_WITH_AES_256_CBC_SHA256";
        break;
      case 0x3Eu:
        result = "TLS_DH_DSS_WITH_AES_128_CBC_SHA256";
        break;
      case 0x3Fu:
        result = "TLS_DH_RSA_WITH_AES_128_CBC_SHA256";
        break;
      case 0x40u:
        result = "TLS_DHE_DSS_WITH_AES_128_CBC_SHA256";
        break;
      case 0x67u:
        result = "TLS_DHE_RSA_WITH_AES_128_CBC_SHA256";
        break;
      case 0x68u:
        result = "TLS_DH_DSS_WITH_AES_256_CBC_SHA256";
        break;
      case 0x69u:
        result = "TLS_DH_RSA_WITH_AES_256_CBC_SHA256";
        break;
      case 0x6Au:
        result = "TLS_DHE_DSS_WITH_AES_256_CBC_SHA256";
        break;
      case 0x6Bu:
        result = "TLS_DHE_RSA_WITH_AES_256_CBC_SHA256";
        break;
      case 0x6Cu:
        result = "TLS_DH_anon_WITH_AES_128_CBC_SHA256";
        break;
      case 0x6Du:
        result = "TLS_DH_anon_WITH_AES_256_CBC_SHA256";
        break;
      case 0x8Bu:
        result = "TLS_PSK_WITH_3DES_EDE_CBC_SHA";
        break;
      case 0x8Cu:
        result = "TLS_PSK_WITH_AES_128_CBC_SHA";
        break;
      case 0x8Du:
        result = "TLS_PSK_WITH_AES_256_CBC_SHA";
        break;
      case 0x8Eu:
        result = "TLS_DHE_PSK_WITH_RC4_128_SHA";
        break;
      case 0x8Fu:
        result = "TLS_DHE_PSK_WITH_3DES_EDE_CBC_SHA";
        break;
      case 0x90u:
        result = "TLS_DHE_PSK_WITH_AES_128_CBC_SHA";
        break;
      case 0x91u:
        result = "TLS_DHE_PSK_WITH_AES_256_CBC_SHA";
        break;
      case 0x92u:
        result = "TLS_RSA_PSK_WITH_RC4_128_SHA";
        break;
      case 0x93u:
        result = "TLS_RSA_PSK_WITH_3DES_EDE_CBC_SHA";
        break;
      case 0x94u:
        result = "TLS_RSA_PSK_WITH_AES_128_CBC_SHA";
        break;
      case 0x95u:
        result = "TLS_RSA_PSK_WITH_AES_256_CBC_SHA";
        break;
      case 0x9Cu:
        result = "TLS_RSA_WITH_AES_128_GCM_SHA256";
        break;
      case 0x9Du:
        result = "TLS_RSA_WITH_AES_256_GCM_SHA384";
        break;
      case 0x9Eu:
        result = "TLS_DHE_RSA_WITH_AES_128_GCM_SHA256";
        break;
      case 0x9Fu:
        result = "TLS_DHE_RSA_WITH_AES_256_GCM_SHA384";
        break;
      case 0xA0u:
        result = "TLS_DH_RSA_WITH_AES_128_GCM_SHA256";
        break;
      case 0xA1u:
        result = "TLS_DH_RSA_WITH_AES_256_GCM_SHA384";
        break;
      case 0xA2u:
        result = "TLS_DHE_DSS_WITH_AES_128_GCM_SHA256";
        break;
      case 0xA3u:
        result = "TLS_DHE_DSS_WITH_AES_256_GCM_SHA384";
        break;
      case 0xA4u:
        result = "TLS_DH_DSS_WITH_AES_128_GCM_SHA256";
        break;
      case 0xA5u:
        result = "TLS_DH_DSS_WITH_AES_256_GCM_SHA384";
        break;
      case 0xA6u:
        result = "TLS_DH_anon_WITH_AES_128_GCM_SHA256";
        break;
      case 0xA7u:
        result = "TLS_DH_anon_WITH_AES_256_GCM_SHA384";
        break;
      case 0xA9u:
        result = "TLS_PSK_WITH_AES_256_GCM_SHA384";
        break;
      case 0xAAu:
        result = "TLS_DHE_PSK_WITH_AES_128_GCM_SHA256";
        break;
      case 0xABu:
        result = "TLS_DHE_PSK_WITH_AES_256_GCM_SHA384";
        break;
      case 0xACu:
        result = "TLS_RSA_PSK_WITH_AES_128_GCM_SHA256";
        break;
      case 0xADu:
        result = "TLS_RSA_PSK_WITH_AES_256_GCM_SHA384";
        break;
      case 0xAEu:
        result = "TLS_PSK_WITH_AES_128_CBC_SHA256";
        break;
      case 0xAFu:
        result = "TLS_PSK_WITH_AES_256_CBC_SHA384";
        break;
      case 0xB0u:
        result = "TLS_PSK_WITH_NULL_SHA256";
        break;
      case 0xB1u:
        result = "TLS_PSK_WITH_NULL_SHA384";
        break;
      case 0xB2u:
        result = "TLS_DHE_PSK_WITH_AES_128_CBC_SHA256";
        break;
      case 0xB3u:
        result = "TLS_DHE_PSK_WITH_AES_256_CBC_SHA384";
        break;
      case 0xB4u:
        result = "TLS_DHE_PSK_WITH_NULL_SHA256";
        break;
      case 0xB5u:
        result = "TLS_DHE_PSK_WITH_NULL_SHA384";
        break;
      case 0xB6u:
        result = "TLS_RSA_PSK_WITH_AES_128_CBC_SHA256";
        break;
      case 0xB7u:
        result = "TLS_RSA_PSK_WITH_AES_256_CBC_SHA384";
        break;
      case 0xB8u:
        result = "TLS_RSA_PSK_WITH_NULL_SHA256";
        break;
      case 0xB9u:
        result = "TLS_RSA_PSK_WITH_NULL_SHA384";
        break;
      default:
        if ( a3 != 255 )
          return "TLS_NULL_WITH_NULL_NULL";
        result = "TLS_EMPTY_RENEGOTIATION_INFO_SCSV";
        break;
    }
  }
  return result;
}
