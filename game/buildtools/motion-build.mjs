import {mkdir} from 'node:fs/promises'
import {suit} from './motion-suit.mjs'
import {keeper} from './motion-keeper.mjs'
await mkdir('studio/payload',{recursive:true})
const filter = process.argv.slice(2)
if(!filter.length||filter.includes('suit'))await suit()
if(!filter.length||filter.includes('keeper'))await keeper()
