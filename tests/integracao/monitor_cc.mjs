import assert from 'node:assert/strict'
import { execFile } from 'node:child_process'
import { mkdir, mkdtemp, writeFile } from 'node:fs/promises'
import { resolve } from 'node:path'
import { pathToFileURL } from 'node:url'
import { promisify } from 'node:util'

// O CTest executa na raiz do Monitor CC. Cada caso usa portas e memórias próprias.
const { createSimulator } = await import(pathToFileURL(resolve('src/server/app.ts')))
const [, , gerador, raiz] = process.argv
await mkdir(raiz, { recursive: true })
const pasta = await mkdtemp(resolve(raiz, 'monitor-cc-'))
console.log('Gravações e prévias em', pasta)

async function testar(cc, linhas, base, esperado) {
  const canal = 'CC' + cc
  const { app, tcpPort } = await createSimulator({ tcpPort: 0, web: false, parity: true })
  try {
    const url = await app.listen({ host: '127.0.0.1', port: 0 })
    async function consultar(recurso) {
      const resposta = await fetch(url + '/api/' + recurso)
      assert.equal(resposta.status, 200)
      return resposta.json()
    }
    const { status, screens } = await consultar('state')
    assert.equal(status.source, 'tcp')
    assert.equal(status.host, '127.0.0.1')
    assert.equal(status.port, tcpPort)
    assert.equal(status.connected, false)
    assert.equal(status.parity, true)
    assert.equal(screens[canal].visibleText, '')
    const { stdout } = await promisify(execFile)(gerador, [String(tcpPort), String(cc)])
    await writeFile(resolve(pasta, canal + '.json'), stdout)
    const { inicio, previas } = JSON.parse(stdout)
    const marca = 'events?after=' + status.lastEvent
    await consultar(marca + '&type=disconnect&wait=3000')
    const eventos = await consultar(marca + '&limit=5000')
    const fim = await consultar('state')
    assert.equal(fim.status.recordingFull, false)
    assert.equal(eventos.at(-1)?.type, 'disconnect')
    assert.equal(eventos.length, fim.status.lastEvent - status.lastEvent)
    eventos.forEach((e, i) => assert.equal(e.id, status.lastEvent + i + 1))
    const bytes = lista => lista.filter(e => e.type === 'rx').map(e => e.hex).join('')
    const cabecalho = Buffer.from('\x013 4 C' + cc + '\r').toString('hex')
    const pares = inicio + previas.map(p => p.hex).join('')
    assert.equal(bytes(eventos), cabecalho + pares + '03')
    assert.equal(fim.status.errors, status.errors)
    const tela = fim.screens[canal]
    assert.equal(tela.mode, 'roll-up')
    assert.equal(tela.rollUpRows, linhas)
    assert.equal(tela.statistics.parityErrors, 0)
    assert.equal(tela.statistics.backspaces, 0)
    assert.equal(tela.statistics.ignoredBackspaces, 0)
    const operacoes = eventos.filter(e => e.type === 'decoder' && e.message !== 'DUPLICATE')
    assert.equal(operacoes.length, pares.length / 4)
    assert.ok(operacoes.every(e => e.channel === canal && e.field === (cc <= 2 ? 1 : 2)))
    assert.deepEqual(operacoes.slice(0, 3).map(e => e.message), ['EDM', 'RU' + linhas, 'PAC'])
    let indice = inicio.length / 4
    for (const { hex, grade } of previas) {
      indice += hex.length / 4
      const e = operacoes[indice - 1]
      assert.equal(e.text, grade.join('\n'))
      assert.equal(e.cursor.row, base)
      assert.equal(e.cursor.column, Math.min(32, grade.at(-1).length + 1))
    }
    assert.deepEqual(tela.lines.map(l => [l.row, l.runs[0].column, l.text]),
      esperado.map((texto, i) => [base - esperado.length + i + 1, 1, texto]))
    if (cc === 1) {
      assert.ok(!operacoes.some(e => e.text.includes('BRASIO')))
      assert.equal(bytes(eventos), '013320342043310d942c942694e0' +
        '4c49cec8c18020c1ce544552494f528094ad94e04f8020c252c1d3494c8003')
    }
    const respostas = eventos.filter(e => e.type === 'tx')
    assert.deepEqual(respostas.map(e => e.hex), ['2a', '2a'])
    assert.equal(bytes(eventos.filter(e => e.id < respostas[0].id)), cabecalho)
    console.log(canal, 'OK', fim.status.rx, 'bytes,', operacoes.length, 'pares,', previas.length, 'prévias')
  } finally {
    try {
      const gravacao = await app.inject({ method: 'GET', url: '/api/recording' })
      assert.equal(gravacao.statusCode, 200)
      await writeFile(resolve(pasta, canal + '.jsonl'), gravacao.body)
    } finally {
      await app.close()
    }
  }
}

await Promise.all([
  testar(1, 3, 15, ['LINHA ANTERIOR', 'O BRASIL']),
  testar(2, 2, 14, ["d'água ■ ■ açaí câmara avô à", 'saúde']),
  testar(3, 4, 4, ['A'.repeat(31), 'Ã ' + 'B'.repeat(30), 'É', 'C'.repeat(32)]),
  testar(4, 3, 12, ['>> ação', 'útil', 'hoje.']),
].map((caso, i) => caso.catch(erro => {
  console.error('CC' + (i + 1), erro)
  process.exitCode = 1
})))
