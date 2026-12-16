# rippled-module — extensões do XRP Ledger para o Detran

Implementação do nó XRP Ledger usado na Arquitetura 2 do Detran. O Fabric coordena a transferência, o XRP Ledger registra a identidade e a emissão, e a XRPL EVM processa o pagamento.

## Amendments locais

- `DetranIBC` habilita o IBC e a verificação das provas do Fabric.
- `DetranAnonCreds` habilita os registros de emissores, artefatos e revogação AnonCreds.

## Extensões do protocolo

| Transação ou objeto | Extensão |
| --- | --- |
| `IBCMessage` e `IBCState` | Light client Fabric MSP, conexões, canais, pacotes, ACKs e timeouts. O ledger registra o estado IBC e fornece provas SHAMap de inclusão e ausência para o Fabric. |
| `AnonCredsPublish` e `AnonCredsRecord` | Autorização de emissores, schemas, definições de credenciais e histórico de revogação de CNH e CRLV. |
| `AnonCredsPublish` na porta `emissao` | Confirma a nova CRLV e grava o ACK junto com a revogação da CRLV anterior, na mesma transação. |
| `DIDSet` e `ledger_entry` | Registram e resolvem o documento do titular, que contém a chave XRP e a prova de vínculo com a conta de pagamento EVM. |

Os RPCs `ibc_info`, `ibc_header`, `ibc_query`, `ibc_packets`, `ibc_tx` e `anoncreds_get` expõem o estado validado ao relayer e ao serviço de credenciais.

## Imagem e testes

O GitHub Actions compila e testa a imagem em cada push para `main`. O Detran baixa `ghcr.io/brunolima2696/rippled-module:main`. A publicação também gera uma tag com o SHA completo do commit.

```bash
docker run --rm --entrypoint /usr/local/bin/xrpld \
  ghcr.io/brunolima2696/rippled-module:main --unittest=IBC,AnonCreds,DID
```
