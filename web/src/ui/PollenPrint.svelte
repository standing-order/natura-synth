<script lang="ts">
  const id = $props.id();
  const ink = (name:string) => 'url(#'+id+name+')';

  // Put the ink flecks in a single, repeatable tile. The illustration is static.
  const grain = Array.from({length:180}, (_, i) => {
    const x = 1 + (i*193 + i*i*37) % 590 / 10;
    const y = 1 + (i*347 + i*i*137) % 610 / 10;
    const w = ((i%7)+3)/10;
    return 'M'+x+' '+y+'l'+w+' -.2l-.2 .6h-'+w+'z';
  }).join('');
  // A slightly flattened poppy head. Individual filaments bend in the direction
  // of growth, with little flattened sacs at their tips.
  const stamens = Array.from({length:46},(_,i)=>{
    const angle = 2*Math.PI*i/46 + .023*Math.sin(7*i);
    const reach = 57 + 6*Math.sin(9*i) + 5*Math.sin(2*i) + 4*Math.sin(3*angle);
    const bend = 5*Math.sin(3*i) + 3;
    const width = 1+.3*Math.cos(i*13);
    return {angle:angle*180/Math.PI,reach,bend,width,tilt:55+28*Math.cos(i*9)};
  });
</script>

<svg class="pollen-print" viewBox="0 0 370 380" preserveAspectRatio="xMidYMid slice"
  width="100%" height="100%" aria-hidden="true" focusable="false">
  <defs>
    <pattern id={id+'screen'} width="4" height="4" patternUnits="userSpaceOnUse" patternTransform="rotate(26)">
      <circle cx="2" cy="2" r="1.06" fill="var(--pollen-black)"/>
    </pattern>
    <pattern id={id+'grain'} width="62" height="64" patternUnits="userSpaceOnUse" patternTransform="rotate(-13)">
      <path d={grain} fill="var(--pollen-paper)"/>
    </pattern>
    <path id={id+'anther'} d="M-4.9 -.1 Q-4 -2.7 -.2 -2.5 Q5.6 -2.7 5.1 -.1 Q4.6 2.2 .9 2.1 Q-5.3 2.4 -4.9 -.1Z"/>
  </defs>

  <path d="M0 0H370V380H0Z" fill="var(--pollen-paper)"/>
  <circle cx="328" cy="43" r="61" fill="var(--pollen-yellow)"/>

  <!-- A cobalt plate with long, knife-cut openings for veins. -->
  <g fill="var(--pollen-blue)">
    <path d="M121 409 C183 340 196 224 147 167 L157 166 Q248 294 143 415Z"/>
    <path d="M178 350 C132 284 91 303 57 314 Q105 307 149 339 C103 317 19 335 -15 300
      C6 369 90 373 167 352Z"/>
    <path d="M178 339 C246 276 195 194 381 114 C356 207 333 235 286 248 L300 224
      Q277 264 229 282 C270 252 309 212 325 176 C293 227 216 260 178 339Z"/>
    <path d="M140 400 Q204 292 287 301 C318 301 348 298 399 254 Q378 323 293 345
       Q252 351 215 374 Q228 350 295 322 Q206 349 166 406Z"/>
    <path d="M127 409 Q39 350 -21 368 L-20 412Z"/>
  </g>
  <path fill={ink('screen')} opacity=".55" d="M206 284 Q246 211 327 164Q281 223 206 284M196 347 Q230 306 300 306 Q247 317 196 347"/>

  <!-- Four uneven folds of vermilion. -->
  <g fill="var(--pollen-red)">
    <path d="M143 172 C102 139 79 82 61 51 Q65 16 97 7 L91 1 C119 -15 152 -9 162 -14
      Q205 -19 214 10 L220 1 C245 7 267 35 266 57 L258 56 Q267 63 266 72 Q227 127 143 172Z"/>
    <path d="M160 150 C190 119 230 85 279 59 L275 55 Q300 51 314 89 L309 87
      Q334 113 321 149 Q317 176 301 186 L302 179 C282 218 241 211 198 185 Q182 183 137 164Z"/>
    <path d="M154 165 Q144 81 75 50 L77 56 C47 30 16 39 -8 45 L-17 167 Q-6 206 30 211 L24 205 Q34 212 43 208 Q90 193 154 165Z"/>
    <path d="M151 151 C174 160 225 203 249 218 L242 218 C270 247 227 289 202 292 L202 286
      C159 319 120 300 95 289 L99 295 Q63 296 44 260 L41 265 C24 250 33 218 57 197 Q98 160 151 151Z"/>
  </g>
  <g fill={ink('screen')} opacity=".52">
    <path d="M75 52 Q122 58 155 151 Q128 98 75 52M152 162 Q202 84 256 71 Q201 111 170 145Z"/>
    <path d="M49 204 Q119 124 157 159 Q101 148 49 204Z M154 151 Q216 175 241 204 Q198 190 154 151"/>
    <path d="M162 161 Q194 170 230 213 Q187 188 162 161"/>
  </g>
  <g fill="var(--pollen-paper)">
    <path d="M49 26 Q69 66 104 95 Q82 66 64 27ZM260 55 Q253 81 214 100 Q252 84 281 55Z"/>
    <path d="M265 222 Q225 200 196 175 Q241 202 273 207ZM9 218 Q53 203 94 167 Q51 201 38 221Z"/>
  </g>
  <path fill="var(--pollen-black)" opacity=".17" d="M96 61 Q138 104 143 134 Q129 97 96 61 M112 51 L139 108Q135 88 112 51
    M167 131Q198 93 210 64 Q204 94 167 131 M154 135 Q169 102 171 60 Q175 94 154 135
    M110 150 Q75 137 17 147 Q83 131 110 150M104 156 Q55 150 41 165 Q62 153 104 156
    M105 149 Q74 123 32 106 Q77 122 105 149 M134 186 Q118 217 89 239 Q111 228 134 186
    M150 184 Q147 230 124 267 Q147 242 150 184M163 192 Q188 243 183 273 Q193 250 163 192
    M178 176Q218 211 225 236 Q216 202 178 176 M196 155Q236 160 281 141 Q240 164 196 155
    M191 147Q252 124 269 100 Q253 120 191 147"/>
  <g transform="translate(149 153) rotate(-19) scale(1 .86)" fill="var(--pollen-black)">
    <path d="M-14 29 Q-45 28 -44 8 Q-40 -2 -37 -4 Q-42 -27 -15 -25
      Q-6 -42 9 -28 Q27 -35 31 -16 Q53 0 30 14 Q32 31 12 28 Q-1 48 -14 29"/>
    {#each stamens as s}
      <g transform={'rotate('+s.angle+')'}>
        <path fill="none" stroke="var(--pollen-black)" stroke-width={s.width} d={'M-2 -17Q'+s.bend+' -36 0 -'+s.reach}/>
        <use href={'#'+id+'anther'} transform={'translate(0 -'+s.reach+') rotate('+s.tilt+') scale('+s.width+')'}/>
      </g>
    {/each}
    <path fill="var(--pollen-yellow)" d="M-19 5 C-26 -7 -14 -19 0 -18 C12 -22 24 -12 22 0 Q23 14 8 17 Q-13 24 -19 5Z"/>
    {#each Array.from({length:11}) as _,i}
      <path d="M-2 0L-1 -16Q0 -19 2 -15L1 -1Z" transform={'rotate('+(i*32.73)+')'}/>
    {/each}
    <circle r="7"/>
  </g>
  <path d="M0 0H370V380H0Z" fill={ink('grain')} opacity=".47"/>
</svg>
