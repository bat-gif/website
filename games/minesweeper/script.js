// Simple Minesweeper implementation
// Features:
// - adjustable rows/cols/mines
// - first-click safe (mines placed after first click)
// - left click reveal, right click flag
// - mobile flag toggle + long press support
// - timer, mine counter, win/lose detection

(() => {
  const boardEl = document.getElementById('board');
  const rowsInput = document.getElementById('rows');
  const colsInput = document.getElementById('cols');
  const minesInput = document.getElementById('mines');
  const newGameBtn = document.getElementById('newGame');
  const flagToggleBtn = document.getElementById('flagToggle');
  const minesLeftEl = document.getElementById('minesLeft');
  const timerEl = document.getElementById('timer');
  const resultEl = document.getElementById('result');

  let rows = 9, cols = 9, mines = 10;
  let grid = []; // array of cell objects
  let firstClick = true;
  let timer = null;
  let seconds = 0;
  let flagsPlaced = 0;
  let gameOver = false;
  let flagMode = false; // mobile-friendly toggle

  function setControlsFromInputs(){
    rows = clampNumber(parseInt(rowsInput.value), 5, 30) || 9;
    cols = clampNumber(parseInt(colsInput.value), 5, 30) || 9;
    const maxMines = Math.max(1, rows*cols - 1);
    mines = clampNumber(parseInt(minesInput.value), 1, maxMines) || Math.min(10, maxMines);
    minesInput.max = maxMines;
  }

  function clampNumber(n, a, b){ return Math.max(a, Math.min(b, n)); }

  function newGame(){
    setControlsFromInputs();
    stopTimer();
    seconds = 0;
    timerEl.textContent = '0';
    firstClick = true;
    flagsPlaced = 0;
    gameOver = false;
    flagMode = false;
    flagToggleBtn.textContent = 'Flag: Off';
    resultEl.textContent = '';
    grid = [];
    for(let r=0;r<rows;r++){
      grid[r] = [];
      for(let c=0;c<cols;c++){
        grid[r][c] = { mine:false, adjacent:0, revealed:false, flagged:false };
      }
    }
    renderBoard();
    updateMinesLeft();
  }

  function startTimer(){
    if(timer) return;
    timer = setInterval(() => {
      seconds++;
      timerEl.textContent = seconds;
    }, 1000);
  }

  function stopTimer(){
    if(timer){ clearInterval(timer); timer = null; }
  }

  function renderBoard(){
    boardEl.innerHTML = '';
    boardEl.style.gridTemplateColumns = `repeat(${cols}, var(--cell-size))`;
    boardEl.style.gridTemplateRows = `repeat(${rows}, var(--cell-size))`;
    for(let r=0;r<rows;r++){
      for(let c=0;c<cols;c++){
        const cell = document.createElement('button');
        cell.className = 'cell';
        cell.dataset.r = r;
        cell.dataset.c = c;
        cell.setAttribute('aria-label', `cell ${r+1},${c+1}`);
        cell.addEventListener('click', onCellClick);
        cell.addEventListener('contextmenu', onCellRightClick);
        // long press support for mobile (flag)
        let pressTimer = null;
        cell.addEventListener('touchstart', (e) => {
          if(gameOver) return;
          pressTimer = setTimeout(() => {
            onCellLongPress(r,c);
          }, 600);
        }, {passive:true});
        cell.addEventListener('touchend', ()=> clearTimeout(pressTimer));
        cell.addEventListener('mousedown', (e) => {
          // prevent text selection/spurious behavior
          e.preventDefault();
        });
        boardEl.appendChild(cell);
      }
    }
    refreshCells();
  }

  function refreshCells(){
    const cells = boardEl.children;
    for(let i=0;i<cells.length;i++){
      const el = cells[i];
      const r = +el.dataset.r, c = +el.dataset.c;
      const data = grid[r][c];
      el.className = 'cell';
      el.textContent = '';
      el.disabled = false;
      if(data.revealed){
        el.classList.add('revealed');
        el.disabled = true;
        if(data.mine){
          el.classList.add('mine');
          el.textContent = '💣';
        } else if(data.adjacent > 0){
          el.textContent = data.adjacent;
          el.classList.add(`number-${data.adjacent}`);
        }
      } else {
        if(data.flagged){
          el.classList.add('flagged');
          el.innerHTML = '<span class="flag">🚩</span>';
        }
      }
    }
  }

  function onCellClick(e){
    if(gameOver) return;
    const r = +e.currentTarget.dataset.r;
    const c = +e.currentTarget.dataset.c;
    if(flagMode){
      toggleFlag(r,c);
      return;
    }
    // if user holds ctrl/alt/meta we interpret as flag too
    if(e.ctrlKey || e.metaKey || e.altKey){
      toggleFlag(r,c);
      return;
    }
    revealCell(r,c);
  }

  function onCellRightClick(e){
    e.preventDefault();
    if(gameOver) return;
    const r = +e.currentTarget.dataset.r;
    const c = +e.currentTarget.dataset.c;
    toggleFlag(r,c);
  }

  function onCellLongPress(r,c){
    // long press toggles flag
    toggleFlag(r,c);
  }

  function toggleFlag(r,c){
    const cell = grid[r][c];
    if(cell.revealed) return;
    cell.flagged = !cell.flagged;
    flagsPlaced += cell.flagged ? 1 : -1;
    updateMinesLeft();
    refreshCells();
    checkWin();
  }

  function updateMinesLeft(){
    minesLeftEl.textContent = Math.max(0, mines - flagsPlaced);
  }

  function revealCell(r,c){
    if(grid[r][c].flagged || grid[r][c].revealed) return;
    if(firstClick){
      placeMines(r,c);
      computeAdjacents();
      firstClick = false;
      startTimer();
    }
    const cell = grid[r][c];
    if(cell.mine){
      // reveal the mine and lose
      cell.revealed = true;
      gameLost();
      return;
    }
    floodReveal(r,c);
    refreshCells();
    checkWin();
  }

  function placeMines(firstR, firstC){
    // place mines randomly but avoid the first clicked cell and its neighbors
    let available = [];
    for(let r=0;r<rows;r++){
      for(let c=0;c<cols;c++){
        if(Math.abs(r-firstR) <=1 && Math.abs(c-firstC) <=1) continue;
        available.push([r,c]);
      }
    }
    shuffleArray(available);
    const placeCount = Math.min(mines, available.length);
    for(let i=0;i<placeCount;i++){
      const [r,c] = available[i];
      grid[r][c].mine = true;
    }
  }

  function computeAdjacents(){
    for(let r=0;r<rows;r++){
      for(let c=0;c<cols;c++){
        if(grid[r][c].mine){ grid[r][c].adjacent = -1; continue; }
        let count = 0;
        iterateNeighbors(r,c, (nr,nc) => {
          if(grid[nr][nc].mine) count++;
        });
        grid[r][c].adjacent = count;
      }
    }
  }

  function floodReveal(r,c){
    const stack = [[r,c]];
    while(stack.length){
      const [cr,cc] = stack.pop();
      const cell = grid[cr][cc];
      if(cell.revealed || cell.flagged) continue;
      cell.revealed = true;
      if(cell.adjacent === 0){
        iterateNeighbors(cr,cc,(nr,nc) => {
          if(!grid[nr][nc].revealed && !grid[nr][nc].mine){
            stack.push([nr,nc]);
          }
        });
      }
    }
  }

  function iterateNeighbors(r,c,fn){
    for(let dr=-1;dr<=1;dr++){
      for(let dc=-1;dc<=1;dc++){
        if(dr===0 && dc===0) continue;
        const nr = r + dr, nc = c + dc;
        if(nr >=0 && nr < rows && nc >=0 && nc < cols){
          fn(nr,nc);
        }
      }
    }
  }

  function checkWin(){
    // win when all non-mine cells are revealed
    let unrevealedNonMines = 0;
    for(let r=0;r<rows;r++){
      for(let c=0;c<cols;c++){
        const cell = grid[r][c];
        if(!cell.revealed && !cell.mine) unrevealedNonMines++;
      }
    }
    if(unrevealedNonMines === 0){
      gameWon();
    }
  }

  function revealAllMines(){
    for(let r=0;r<rows;r++){
      for(let c=0;c<cols;c++){
        if(grid[r][c].mine){
          grid[r][c].revealed = true;
        }
      }
    }
  }

  function gameLost(){
    gameOver = true;
    stopTimer();
    revealAllMines();
    refreshCells();
    resultEl.textContent = 'You Lost 💥';
  }

  function gameWon(){
    gameOver = true;
    stopTimer();
    // mark remaining mines with flags
    for(let r=0;r<rows;r++){
      for(let c=0;c<cols;c++){
        if(grid[r][c].mine) grid[r][c].flagged = true;
      }
    }
    refreshCells();
    resultEl.textContent = `You Won 🎉 (${seconds}s)`;
  }

  // Utils
  function shuffleArray(arr){
    for(let i=arr.length-1;i>0;i--){
      const j = Math.floor(Math.random()*(i+1));
      [arr[i], arr[j]] = [arr[j], arr[i]];
    }
  }

  // Hook up controls
  newGameBtn.addEventListener('click', newGame);
  flagToggleBtn.addEventListener('click', () => {
    flagMode = !flagMode;
    flagToggleBtn.textContent = `Flag: ${flagMode ? 'On' : 'Off'}`;
  });

  // sync inputs and create initial board
  rowsInput.addEventListener('change', () => { setControlsFromInputs(); newGame(); });
  colsInput.addEventListener('change', () => { setControlsFromInputs(); newGame(); });
  minesInput.addEventListener('change', () => { setControlsFromInputs(); newGame(); });

  // disable context menu on board
  boardEl.addEventListener('contextmenu', (e) => e.preventDefault());

  // initial launch
  newGame();

  // Expose for debugging convenience (optional)
  window.minesweeper = {
    newGame: newGame
  };
})();