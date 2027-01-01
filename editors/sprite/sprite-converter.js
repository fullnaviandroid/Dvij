class SpriteConverter {
    constructor() {
        this.canvas = document.getElementById('spriteCanvas');
        this.ctx = this.canvas.getContext('2d');
        this.currentColor = 1; // 1: черный, 0: белый, 2: прозрачный
        this.pixelSize = 20;
        this.width = 16;
        this.height = 16;
        this.isDrawing = false;
		this.name = "";
        
        // Структура для хранения данных как в C++
        this.spriteData = {
			names: [],
            widths: [],      // Массив ширин
            heights: [],     // Массив высот
            headers: [],     // Массив startIndex
            transparency: [], // Массив флагов прозрачности (0/1)
            bitmaps: []      // Массив битмапов
        };
        
        this.init();
    }
    
    init() {
        this.createCanvas();
        this.setupEventListeners();
        this.updateSpriteInfo();
        this.setupDragAndDrop();
    }
    
	reName(name) {
		this.name=name;
	}
	
    // Настройка drag and drop
    setupDragAndDrop() {
        const container = document.querySelector('.container');
        
        container.addEventListener('dragover', (e) => {
            e.preventDefault();
            container.style.outline = '2px dashed #3498db';
        });
        
        container.addEventListener('dragleave', (e) => {
            e.preventDefault();
            container.style.outline = '';
        });
        
        container.addEventListener('drop', (e) => {
            e.preventDefault();
            container.style.outline = '';
            
            const files = e.dataTransfer.files;
            if (files.length > 0 && files[0].type.startsWith('image/')) {
                this.importImage({ target: { files: files } });
            }
        });
    }
    
    createCanvas() {
        const width = parseInt(document.getElementById('width').value);
        const height = parseInt(document.getElementById('height').value);
        
        if (width > 0 && height > 0 && width <= 64 && height <= 64) {
            this.width = width;
            this.height = height;
            
            // Сохраняем текущее содержимое canvas
            const oldCanvas = this.canvas;
            const oldCtx = this.ctx;
            
            // Создаем новый canvas
            this.canvas.width = width * this.pixelSize;
            this.canvas.height = height * this.pixelSize;
            
            // Очищаем новый canvas белым фоном
            this.ctx.fillStyle = 'white';
            this.ctx.fillRect(0, 0, this.canvas.width, this.canvas.height);
            
            // Если был предыдущий canvas, масштабируем и копируем содержимое
            if (oldCanvas && oldCanvas.width > 0 && oldCanvas.height > 0) {
                this.ctx.drawImage(
                    oldCanvas,
                    0, 0, oldCanvas.width, oldCanvas.height,
                    0, 0, this.canvas.width, this.canvas.height
                );
            }
            
            this.drawGrid();
        }
    }
    
    updatePixelSize() {
        const newPixelSize = parseInt(document.getElementById('pixelSize').value);
        
        if (newPixelSize !== this.pixelSize) {
            // Сохраняем текущее изображение
            const currentImage = new Image();
            currentImage.src = this.canvas.toDataURL();
            
            currentImage.onload = () => {
                this.pixelSize = newPixelSize;
                
                // Устанавливаем новые размеры canvas
                this.canvas.width = this.width * this.pixelSize;
                this.canvas.height = this.height * this.pixelSize;
                
                // Очищаем белым фоном
                this.ctx.fillStyle = 'white';
                this.ctx.fillRect(0, 0, this.canvas.width, this.canvas.height);
                
                // Рисуем сохраненное изображение с новым масштабом
                this.ctx.drawImage(
                    currentImage,
                    0, 0, this.width, this.height,
                    0, 0, this.canvas.width, this.canvas.height
                );
                
                this.drawGrid();
            };
        }
    }
    
    drawGrid() {
        // Сохраняем текущее состояние canvas
        this.ctx.save();
        
        // Рисуем сетку поверх существующего содержимого
        this.ctx.strokeStyle = 'rgba(221, 221, 221, 0.7)'; // Полупрозрачная сетка
        this.ctx.lineWidth = 1;
        
        // Вертикальные линии
        for (let x = 0; x <= this.width; x++) {
            this.ctx.beginPath();
            this.ctx.moveTo(x * this.pixelSize + 0.5, 0); // +0.5 для четких пикселей
            this.ctx.lineTo(x * this.pixelSize + 0.5, this.height * this.pixelSize);
            this.ctx.stroke();
        }
        
        // Горизонтальные линии
        for (let y = 0; y <= this.height; y++) {
            this.ctx.beginPath();
            this.ctx.moveTo(0, y * this.pixelSize + 0.5);
            this.ctx.lineTo(this.width * this.pixelSize, y * this.pixelSize + 0.5);
            this.ctx.stroke();
        }
        
        // Восстанавливаем состояние
        this.ctx.restore();
    }
    
    setupEventListeners() {
        this.canvas.addEventListener('mousedown', (e) => {
            this.isDrawing = true;
            this.drawPixel(e);
        });
        
        this.canvas.addEventListener('mousemove', (e) => {
            if (this.isDrawing) {
                this.drawPixel(e);
            }
        });
        
        this.canvas.addEventListener('mouseup', () => {
            this.isDrawing = false;
        });
        
        this.canvas.addEventListener('mouseleave', () => {
            this.isDrawing = false;
        });
    }
    
    drawPixel(e) {
        const rect = this.canvas.getBoundingClientRect();
        const x = Math.floor((e.clientX - rect.left) / this.pixelSize);
        const y = Math.floor((e.clientY - rect.top) / this.pixelSize);
        
        if (x >= 0 && x < this.width && y >= 0 && y < this.height) {
            this.redrawWithoutGrid();
            
            if (this.currentColor === 1) {
                // Черный - полностью непрозрачный
                this.ctx.fillStyle = 'black';
                this.ctx.fillRect(x * this.pixelSize, y * this.pixelSize, this.pixelSize, this.pixelSize);
            } else if (this.currentColor === 0) {
                // Белый - полностью непрозрачный
                this.ctx.fillStyle = 'white';
                this.ctx.fillRect(x * this.pixelSize, y * this.pixelSize, this.pixelSize, this.pixelSize);
            } else {
                // Прозрачный - рисуем шаблон
                this.drawTransparentPixel(x, y);
            }
            
            this.drawGrid();
        }
    }

    // Рисование прозрачного пикселя с шаблоном
    drawTransparentPixel(x, y) {
        const size = this.pixelSize;
        const xPos = x * size;
        const yPos = y * size;
        
        // Очищаем область
        this.ctx.clearRect(xPos, yPos, size, size);
        
        // Рисуем шаблон прозрачности (шахматная доска)
        this.ctx.fillStyle = 'rgba(200, 200, 200, 0.5)';
        const patternSize = size / 4;
        for (let py = 0; py < size; py += patternSize * 2) {
            for (let px = 0; px < size; px += patternSize * 2) {
                this.ctx.fillRect(xPos + px, yPos + py, patternSize, patternSize);
                this.ctx.fillRect(xPos + px + patternSize, yPos + py + patternSize, patternSize, patternSize);
            }
        }
    }

    // Вспомогательная функция для перерисовки без сетки
    redrawWithoutGrid() {
        // Создаем временный canvas
        const tempCanvas = document.createElement('canvas');
        tempCanvas.width = this.canvas.width;
        tempCanvas.height = this.canvas.height;
        const tempCtx = tempCanvas.getContext('2d');
        
        // Копируем содержимое без сетки
        const imageData = this.ctx.getImageData(0, 0, this.canvas.width, this.canvas.height);
        tempCtx.putImageData(imageData, 0, 0);
        
        // Очищаем основной canvas и рисуем только содержимое
        this.ctx.clearRect(0, 0, this.canvas.width, this.canvas.height);
        this.ctx.drawImage(tempCanvas, 0, 0);
    }
    
    setColor(color) {
        this.currentColor = color;
        document.querySelectorAll('.color-btn').forEach(btn => {
            btn.classList.remove('active');
        });
        document.querySelector(`.color-btn[data-color="${color}"]`).classList.add('active');
    }
    
    clearCanvas() {
        // Очищаем белым фоном вместо полной очистки
        this.ctx.fillStyle = 'white';
        this.ctx.fillRect(0, 0, this.canvas.width, this.canvas.height);
        this.drawGrid();
    }
    
    fillCanvas() {
        this.ctx.fillStyle = 'black';
        this.ctx.fillRect(0, 0, this.canvas.width, this.canvas.height);
        this.drawGrid();
    }
    
    invertCanvas() {
        const imageData = this.ctx.getImageData(0, 0, this.canvas.width, this.canvas.height);
        const data = imageData.data;
        
        for (let i = 0; i < data.length; i += 4) {
            // Инвертируем только если это не прозрачный пиксель
            if (data[i + 3] > 0) {
                data[i] = 255 - data[i];     // R
                data[i + 1] = 255 - data[i + 1]; // G
                data[i + 2] = 255 - data[i + 2]; // B
            }
        }
        
        this.ctx.putImageData(imageData, 0, 0);
        this.drawGrid();
    }
    
    // Проверка наличия прозрачных пикселей
    checkTransparency() {
        const tempCanvas = document.createElement('canvas');
        tempCanvas.width = this.width;
        tempCanvas.height = this.height;
        const tempCtx = tempCanvas.getContext('2d');
        
        // Масштабируем изображение до 1x1 пиксель на canvas
        tempCtx.drawImage(
            this.canvas,
            0, 0, this.canvas.width, this.canvas.height,
            0, 0, this.width, this.height
        );
        
        const imageData = tempCtx.getImageData(0, 0, this.width, this.height);
        const data = imageData.data;
        
        for (let y = 0; y < this.height; y++) {
            for (let x = 0; x < this.width; x++) {
                const index = (y * this.width + x) * 4;
                const alpha = data[index + 3];
                
                // Пиксель считается прозрачным если alpha < 128
                if (alpha < 128) {
                    return true;
                }
            }
        }
        return false;
    }

    // Кодирование спрайта в битовый массив с поддержкой прозрачности
    encodeSprite() {
        // Проверяем, есть ли прозрачные пиксели
        const hasTransparency = this.checkTransparency();
        
        if (hasTransparency) {
            // 2-битное кодирование: [прозрачность, цвет]
            return this.encodeSprite2Bit();
        } else {
            // 1-битное кодирование: только цвет
            return this.encodeSprite1Bit();
        }
    }

    // 1-битное кодирование (только цвет)
    encodeSprite1Bit() {
        const bytes = [];
        let currentByte = 0;
        let bitPosition = 0;
        
        const tempCanvas = document.createElement('canvas');
        tempCanvas.width = this.width;
        tempCanvas.height = this.height;
        const tempCtx = tempCanvas.getContext('2d');
        
        tempCtx.drawImage(
            this.canvas,
            0, 0, this.canvas.width, this.canvas.height,
            0, 0, this.width, this.height
        );
        
        const imageData = tempCtx.getImageData(0, 0, this.width, this.height);
        const data = imageData.data;
        
        for (let y = 0; y < this.height; y++) {
            for (let x = 0; x < this.width; x++) {
                const index = (y * this.width + x) * 4;
                const r = data[index];
                const g = data[index + 1];
                const b = data[index + 2];
                const alpha = data[index + 3];
                
                // Пиксель считается черным если не прозрачный и темный
                const brightness = (r + g + b) / 3;
                const isBlack = alpha >= 128 && brightness < 128;
                
                if (isBlack) {
                    currentByte |= (1 << (7 - bitPosition));
                }
                
                bitPosition++;
                
                if (bitPosition === 8) {
                    bytes.push(currentByte);
                    currentByte = 0;
                    bitPosition = 0;
                }
            }
        }
        
        if (bitPosition > 0) {
            bytes.push(currentByte);
        }
        
        return bytes;
    }

    // 2-битное кодирование (прозрачность + цвет)
    encodeSprite2Bit() {
        const bytes = [];
        let currentByte = 0;
        let bitPosition = 0;
        
        const tempCanvas = document.createElement('canvas');
        tempCanvas.width = this.width;
        tempCanvas.height = this.height;
        const tempCtx = tempCanvas.getContext('2d');
        
        tempCtx.drawImage(
            this.canvas,
            0, 0, this.canvas.width, this.canvas.height,
            0, 0, this.width, this.height
        );
        
        const imageData = tempCtx.getImageData(0, 0, this.width, this.height);
        const data = imageData.data;
        
        for (let y = 0; y < this.height; y++) {
            for (let x = 0; x < this.width; x++) {
                const index = (y * this.width + x) * 4;
                const r = data[index];
                const g = data[index + 1];
                const b = data[index + 2];
                const alpha = data[index + 3];
                
                const brightness = (r + g + b) / 3;
                const isTransparent = alpha < 128;
                const isBlack = brightness < 128;
                
                // Кодируем: [прозрачность, цвет]
                // 00 - прозрачный (не важно цвет)
                // 10 - непрозрачный белый
                // 11 - непрозрачный черный
                
                if (!isTransparent) {
                    // Бит прозрачности = 1 (непрозрачный)
                    currentByte |= (1 << (7 - bitPosition));
                    bitPosition++;
                    
                    // Бит цвета = 1 если черный, 0 если белый
                    if (isBlack) {
                        currentByte |= (1 << (7 - bitPosition));
                    }
                    bitPosition++;
                } else {
                    // Прозрачный пиксель: биты = 00
                    bitPosition += 2; // Просто пропускаем 2 бита (остаются 0)
                }
                
                // Если заполнили байт, сохраняем
                if (bitPosition >= 8) {
                    bytes.push(currentByte);
                    currentByte = 0;
                    bitPosition = bitPosition - 8;
                }
            }
        }
        
        // Добавляем последний неполный байт
        if (bitPosition > 0) {
            bytes.push(currentByte);
        }
        
        return bytes;
    }
    
    // Декодирование спрайта с поддержкой прозрачности
    decodeSprite(bytes, width, height, hasTransparency = false) {
        this.width = width;
        this.height = height;
        this.createCanvas();
        
        if (hasTransparency) {
            this.decodeSprite2Bit(bytes, width, height);
        } else {
            this.decodeSprite1Bit(bytes, width, height);
        }
        
        this.drawGrid();
    }

    decodeSprite1Bit(bytes, width, height) {
        let bitPosition = 0;
        let byteIndex = 0;
        let currentByte = bytes[byteIndex];
        
        for (let y = 0; y < height; y++) {
            for (let x = 0; x < width; x++) {
                const isBlack = (currentByte & (1 << (7 - bitPosition))) !== 0;
                
                if (isBlack) {
                    this.ctx.fillStyle = 'black';
                    this.ctx.fillRect(x * this.pixelSize, y * this.pixelSize, this.pixelSize, this.pixelSize);
                } else {
                    this.ctx.fillStyle = 'white';
                    this.ctx.fillRect(x * this.pixelSize, y * this.pixelSize, this.pixelSize, this.pixelSize);
                }
                
                bitPosition++;
                if (bitPosition === 8) {
                    bitPosition = 0;
                    byteIndex++;
                    if (byteIndex < bytes.length) {
                        currentByte = bytes[byteIndex];
                    }
                }
            }
        }
    }

    decodeSprite2Bit(bytes, width, height) {
        let bitPosition = 0;
        let byteIndex = 0;
        let currentByte = bytes[byteIndex];
        
        for (let y = 0; y < height; y++) {
            for (let x = 0; x < width; x++) {
                // Читаем первый бит (прозрачность)
                const isOpaque = (currentByte & (1 << (7 - bitPosition))) !== 0;
                bitPosition++;
                
                if (bitPosition >= 8) {
                    bitPosition = 0;
                    byteIndex++;
                    if (byteIndex < bytes.length) {
                        currentByte = bytes[byteIndex];
                    }
                }
                
                if (isOpaque) {
                    // Читаем второй бит (цвет)
                    const isBlack = (currentByte & (1 << (7 - bitPosition))) !== 0;
                    bitPosition++;
                    
                    if (isBlack) {
                        this.ctx.fillStyle = 'black';
                        this.ctx.fillRect(x * this.pixelSize, y * this.pixelSize, this.pixelSize, this.pixelSize);
                    } else {
                        this.ctx.fillStyle = 'white';
                        this.ctx.fillRect(x * this.pixelSize, y * this.pixelSize, this.pixelSize, this.pixelSize);
                    }
                } else {
                    // Пропускаем второй бит для прозрачного пикселя
					this.drawTransparentPixel(x, y);
                    bitPosition++;
                    // Оставляем прозрачным (уже очищено при создании canvas)
                }
                
                if (bitPosition >= 8) {
                    bitPosition = 0;
                    byteIndex++;
                    if (byteIndex < bytes.length) {
                        currentByte = bytes[byteIndex];
                    }
                }
            }
        }
    }
    
    saveSprite() {
		const hasTransparency = this.checkTransparency();
		const bytes = this.encodeSprite();
		
		// Получаем текущие спрайты
		const currentSprites = [];
		for (let i = 0; i < this.spriteData.widths.length; i++) {
			currentSprites.push(this.getSpriteData(i));
		}
		
		// Добавляем новый спрайт
		currentSprites.push({
			name: this.name,
			width: this.width,
			height: this.height,
			hasTransparency: hasTransparency,
			bytes: bytes,
			totalBytes: bytes.length
		});
		
		// Перестраиваем данные
		this.rebuildAllData(currentSprites);
		
		const spriteCount = this.spriteData.widths.length;
		this.moveSpriteTo(spriteCount-1);
		
		// Обновляем интерфейс
		this.updateSpriteList();
		this.updateSpriteInfo();
	}
    
    updateSpriteInfo() {
        const hasTransparency = this.checkTransparency();
        const bytes = this.encodeSprite();
        const bitsPerPixel = hasTransparency ? 2 : 1;
        const infoElement = document.getElementById('spriteInfo');
        infoElement.textContent = `Спрайт: ${this.width}x${this.height} пикселей, ${bytes.length} байт данных, ${bitsPerPixel}-бит${hasTransparency ? ' (с прозрачностью)' : ''}`;
    }
    
    updateSpriteList() {
		const listElement = document.getElementById('spriteList');
		listElement.innerHTML = '';
		
		const spriteCount = this.spriteData.widths.length;
		
		if (spriteCount === 0) {
			listElement.innerHTML = '<p>Нет сохраненных спрайтов</p>';
			return;
		}
		
		for (let i = 0; i < spriteCount; i++) {
			const name = this.spriteData.names[i];
			const width = this.spriteData.widths[i];
			const height = this.spriteData.heights[i];
			const startIndex = this.spriteData.headers[i];
			const hasTransparency = this.spriteData.transparency[i] === 1;
			const bitsPerPixel = hasTransparency ? 2 : 1;
			const totalBytes = Math.ceil(width * height * bitsPerPixel / 8);
			const bytes = this.spriteData.bitmaps.slice(startIndex, startIndex + totalBytes);
			
			const spriteDiv = document.createElement('div');
			spriteDiv.className = 'sprite-item';
			spriteDiv.style.marginBottom = '15px';
			spriteDiv.style.padding = '10px';
			spriteDiv.style.border = '1px solid #ddd';
			spriteDiv.style.borderRadius = '5px';
			spriteDiv.style.background = '#f9f9f9';
			
			spriteDiv.innerHTML = `
				<div style="display: flex; align-items: center; gap: 15px;position: relative;">
					<div style="position: absolute; top: 0px; right: 0px;">
						<canvas id="preview-${i}" width="${width * 2}" height="${height * 2}" 
								style="border: 1px solid #ccc; background: white;"></canvas>
					</div>
					<div style="flex-grow: 1;">
						<p style="margin: 0 0 5px 0; font-weight: bold;">Спрайт ${i + 1}${name==''?'<br>Псевдоним:---':'<br>Псевдоним: '+name} </p>
						<p style="margin: 0 0 3px 0; font-size: 12px;">Размер: ${width}x${height}</p>
						<p style="margin: 0 0 3px 0; font-size: 12px;">${hasTransparency ? '2-бит с прозрачностью' : '1-бит'}</p>
						<p style="margin: 0 0 3px 0; font-size: 12px;">Байты: ${startIndex}-${startIndex + totalBytes - 1}</p>
						<p style="margin: 0 0 8px 0; font-size: 12px;">Всего: ${totalBytes} байт</p>
						
						<div style="display: flex; gap: 5px; flex-wrap: wrap; margin-bottom: 5px;">
							<button onclick="spriteConverter.loadSprite(${i})" style="font-size: 11px; padding: 3px 6px;">Загрузить</button>
							<button onclick="spriteConverter.resaveSprite(${i})" style="font-size: 11px; padding: 3px 6px; background: #27ae60;">Редактировать</button>
							<button onclick="spriteConverter.exportSingleSprite(${i})" style="font-size: 11px; padding: 3px 6px; background: #f39c12;">Экспорт</button>
							<button onclick="spriteConverter.deleteSprite(${i})" style="font-size: 11px; padding: 3px 6px; background: #e74c3c;">Удалить</button>
						</div>
						
						<div style="display: flex; gap: 5px;">
							<button onclick="spriteConverter.moveSpriteUp(${i})" 
									style="font-size: 11px; padding: 3px 6px; background: #95a5a6; ${i === 0 ? 'opacity: 0.5; cursor: not-allowed;' : ''}" 
									${i === 0 ? 'disabled' : ''}>
								↑ Вверх
							</button>
							<button onclick="spriteConverter.moveSpriteDown(${i})" 
									style="font-size: 11px; padding: 3px 6px; background: #95a5a6; ${i === spriteCount-1 ? 'opacity: 0.5; cursor: not-allowed;' : ''}" 
									${i === spriteCount-1 ? 'disabled' : ''}>
								↓ Вниз
							</button>
							<button onclick="spriteConverter.moveSpriteTo(${i})" 
									style="font-size: 11px; padding: 3px 6px; background: #95a5a6;">Переместить</button>
						</div>
					</div>
				</div>
			`;
			
			listElement.appendChild(spriteDiv);
			
			// Отрисовываем миниатюру после добавления в DOM
			setTimeout(() => {
				this.drawSpritePreview(i, bytes, width, height, hasTransparency);
			}, 0);
		}
	}

    // Отрисовка preview спрайта
    drawSpritePreview(index, bytes, width, height, hasTransparency) {
        const canvas = document.getElementById(`preview-${index}`);
        if (!canvas) return;
        
        const ctx = canvas.getContext('2d');
        const scale = 2; // Масштаб для лучшей видимости
        
        // Очищаем canvas
        ctx.clearRect(0, 0, canvas.width, canvas.height);
        ctx.fillStyle = 'white';
        ctx.fillRect(0, 0, canvas.width, canvas.height);
        
        if (hasTransparency) {
            // 2-битное декодирование
            this.drawSpritePreview2Bit(ctx, bytes, width, height, scale);
        } else {
            // 1-битное декодирование
            this.drawSpritePreview1Bit(ctx, bytes, width, height, scale);
        }
        
        // Добавляем рамку
        ctx.strokeStyle = '#ccc';
        ctx.lineWidth = 1;
        ctx.strokeRect(0, 0, width * scale, height * scale);
    }

    drawSpritePreview1Bit(ctx, bytes, width, height, scale) {
        let bitPosition = 0;
        let byteIndex = 0;
        let currentByte = bytes[byteIndex];
        
        for (let y = 0; y < height; y++) {
            for (let x = 0; x < width; x++) {
                const isBlack = (currentByte & (1 << (7 - bitPosition))) !== 0;
                
                if (isBlack) {
                    ctx.fillStyle = 'black';
                    ctx.fillRect(x * scale, y * scale, scale, scale);
                }
                
                bitPosition++;
                if (bitPosition === 8) {
                    bitPosition = 0;
                    byteIndex++;
                    if (byteIndex < bytes.length) {
                        currentByte = bytes[byteIndex];
                    }
                }
            }
        }
    }

    drawSpritePreview2Bit(ctx, bytes, width, height, scale) {
        let bitPosition = 0;
        let byteIndex = 0;
        let currentByte = bytes[byteIndex];
        
        for (let y = 0; y < height; y++) {
            for (let x = 0; x < width; x++) {
                // Читаем первый бит (прозрачность)
                const isOpaque = (currentByte & (1 << (7 - bitPosition))) !== 0;
                bitPosition++;
                
                if (bitPosition >= 8) {
                    bitPosition = 0;
                    byteIndex++;
                    if (byteIndex < bytes.length) {
                        currentByte = bytes[byteIndex];
                    }
                }
                
                if (isOpaque) {
                    // Читаем второй бит (цвет)
                    const isBlack = (currentByte & (1 << (7 - bitPosition))) !== 0;
                    bitPosition++;
                    
                    if (isBlack) {
                        ctx.fillStyle = 'black';
                        ctx.fillRect(x * scale, y * scale, scale, scale);
                    }
                    // Белый - не рисуем, оставляем фон
                } else {
                    // Пропускаем второй бит для прозрачного пикселя
                    bitPosition++;
                    // Рисуем шаблон прозрачности
                    ctx.fillStyle = 'rgba(200, 200, 200, 0.5)';
                    const patternSize = scale / 2;
                    if ((x + y) % 2 === 0) {
                        ctx.fillRect(x * scale, y * scale, patternSize, patternSize);
                    }
                }
                
                if (bitPosition >= 8) {
                    bitPosition = 0;
                    byteIndex++;
                    if (byteIndex < bytes.length) {
                        currentByte = bytes[byteIndex];
                    }
                }
            }
        }
    }

    // Функция для экспорта отдельного спрайта
    exportSingleSprite(index) {
		const name = this.spriteData.names[index];
        const width = this.spriteData.widths[index];
        const height = this.spriteData.heights[index];
        const startIndex = this.spriteData.headers[index];
        const hasTransparency = this.spriteData.transparency[index] === 1;
        const bitsPerPixel = hasTransparency ? 2 : 1;
        const totalBytes = Math.ceil(width * height * bitsPerPixel / 8);
        const bytes = this.spriteData.bitmaps.slice(startIndex, startIndex + totalBytes);
        
        const spriteData = {
            version: '1.0',
            timestamp: new Date().toISOString(),
            description: `Отдельный спрайт ${index} - ${width}x${height} ${hasTransparency ? '2-бит' : '1-бит'}`,
            data: {
                width: width,
                height: height,
                transparency: hasTransparency,
                bitmaps: bytes
            },
            metadata: {
                totalBytes: totalBytes,
                totalBits: width * height * bitsPerPixel,
                bitsPerPixel: bitsPerPixel
            }
        };
        
        const jsonString = JSON.stringify(spriteData, null, 2);
        const blob = new Blob([jsonString], { type: 'application/json' });
        
        // Создаем ссылку для скачивания
        const url = URL.createObjectURL(blob);
        const a = document.createElement('a');
        a.href = url;
        a.download = `sprite_${index}_${width}x${height}_${hasTransparency ? '2bit' : '1bit'}.json`;
        document.body.appendChild(a);
        a.click();
        document.body.removeChild(a);
        URL.revokeObjectURL(url);
        
    }
    
    loadSprite(index) {
        if (this.currentResaveIndex !== undefined && index !== this.currentResaveIndex) {
            if (!confirm('Пересохранение в процессе. Загрузить другой спрайт и отменить пересохранение?')) {
                return;
            }
            this.cancelResave();
        }
        
        const name = this.spriteData.names[index];
		const width = this.spriteData.widths[index];
        const height = this.spriteData.heights[index];
        const startIndex = this.spriteData.headers[index];
        const hasTransparency = this.spriteData.transparency[index] === 1;
        const bitsPerPixel = hasTransparency ? 2 : 1;
        const totalBytes = Math.ceil(width * height * bitsPerPixel / 8);
        const bytes = this.spriteData.bitmaps.slice(startIndex, startIndex + totalBytes);
        
        document.getElementById('nameSprite').value = name;
		document.getElementById('width').value = width;
        document.getElementById('height').value = height;
        
        this.decodeSprite(bytes, width, height, hasTransparency);
    }
    
    deleteSprite(index) {
		const name = this.spriteData.names[index];
        const width = this.spriteData.widths[index];
        const height = this.spriteData.heights[index];
        const startIndex = this.spriteData.headers[index];
        const hasTransparency = this.spriteData.transparency[index] === 1;
        const bitsPerPixel = hasTransparency ? 2 : 1;
        const totalBytes = Math.ceil(width * height * bitsPerPixel / 8);
        
        // Удаляем данные из всех массивов
		this.spriteData.names.splice(index, 1);
        this.spriteData.widths.splice(index, 1);
        this.spriteData.heights.splice(index, 1);
        this.spriteData.headers.splice(index, 1);
        this.spriteData.transparency.splice(index, 1);
        this.spriteData.bitmaps.splice(startIndex, totalBytes);
        
        // Обновляем индексы в оставшихся заголовках
        for (let i = index; i < this.spriteData.headers.length; i++) {
            if (this.spriteData.headers[i] > startIndex) {
                this.spriteData.headers[i] -= totalBytes;
            }
        }
        
        this.updateSpriteList();
    }
    
    generateCode() {
        if (this.spriteData.widths.length === 0) {
            document.getElementById('codeOutput').textContent = '// Нет данных для генерации кода';
            return;
        }

        // Проверяем, не находится ли уже JSON в выводе
        const currentOutput = document.getElementById('codeOutput').textContent;
        if (currentOutput.trim().startsWith('{')) {
            // Если уже показываем JSON, генерируем C++ код
            this.generateCppCode();
        } else {
            // Иначе генерируем C++ код
            this.generateCppCode();
        }
    }

    // Вынесем генерацию C++ кода в отдельную функцию
    generateCppCode() {
        if (this.spriteData.widths.length === 0) {
            document.getElementById('codeOutput').textContent = '// Нет данных для генерации кода';
            return;
        }
        
        let code = '// Автоматически сгенерированный код\n\n';
		
		code += '// Формат с поддержкой прозрачности\n\n';
        
        code += 'namespace spr {\n    ';
		let perv=true;
        for (let i = 0; i < this.spriteData.names.length; i++) {
			if(this.spriteData.names[i]!==''){
				if (!perv) {
					code += '\n    ';
				}
				perv=false;
				code += `constexpr uint8_t ${this.spriteData.names[i]} = ${i};`;
				
			}
        }
        code += '\n};\n\n';
		
        code += '// Формат с поддержкой прозрачности\n\n';
        
        code += 'const SpriteData spriteData[] PROGMEM = {\n    ';
		code += '// width, height, frames, transparency, head\n    ';
        for (let i = 0; i < this.spriteData.widths.length; i++) {
			code += "{";
            code += this.spriteData.widths[i] + ', ';
			code += this.spriteData.heights[i] + ', ';
			code += '0, ';
			code += this.spriteData.transparency[i] + ', ';
			code += this.spriteData.headers[i];
			code += "}";
            if (i < this.spriteData.widths.length - 1) {
                code += ', ';
                if ((i + 1) % 4 === 0) code += '\n    ';
            }
        }
        code += '\n};\n\n';
        
        
        // Массив битмапов
        code += '// Массив битмапов спрайтов (непрерывный битовый поток)\n';
        code += 'const uint8_t spriteBitmaps[] PROGMEM = {\n    ';
        
        for (let i = 0; i < this.spriteData.bitmaps.length; i++) {
            const byte = this.spriteData.bitmaps[i];
            const bitString = byte.toString(2).padStart(8, '0');
            //code += 'B' + bitString;
			code += '' + byte;
            
            if (i < this.spriteData.bitmaps.length - 1) {
                code += ', ';
                if ((i + 1) % 40 === 0) code += '\n    ';
            }
        }
        
        code += '\n};\n\n';
        
        // Детальная информация
        code += '// Детальная информация о спрайтах:\n';
        for (let i = 0; i < this.spriteData.widths.length; i++) {
            const width = this.spriteData.widths[i];
            const height = this.spriteData.heights[i];
            const startIndex = this.spriteData.headers[i];
            const hasTransparency = this.spriteData.transparency[i];
            const totalPixels = width * height;
            const bitsPerPixel = hasTransparency ? 2 : 1;
            const totalBytes = Math.ceil(totalPixels * bitsPerPixel / 8);
            
            code += `// Спрайт ${i}: ${width}x${height}, ${hasTransparency ? '2-бит' : '1-бит'}, байты ${startIndex}-${startIndex + totalBytes - 1} (${totalBytes} байт)\n`;
        }
        
        document.getElementById('codeOutput').textContent = code;
    }
    
    copyCode() {
        const codeElement = document.getElementById('codeOutput');
        const textArea = document.createElement('textarea');
        textArea.value = codeElement.textContent;
        document.body.appendChild(textArea);
        textArea.select();
        document.execCommand('copy');
        document.body.removeChild(textArea);
    }
    
    // Экспорт данных в JSON
    exportJSON() {
        if (this.spriteData.widths.length === 0) {
            return;
        }

        const exportData = {
            version: '1.0',
            timestamp: new Date().toISOString(),
            description: 'Монохромные спрайты с поддержкой прозрачности',
            data: {
				names: this.spriteData.names,
                widths: this.spriteData.widths,
                heights: this.spriteData.heights,
                headers: this.spriteData.headers,
                transparency: this.spriteData.transparency,
                bitmaps: this.spriteData.bitmaps
            },
            metadata: this.generateMetadata()
        };

        const jsonString = JSON.stringify(exportData, null, 2);
        const blob = new Blob([jsonString], { type: 'application/json' });
        
        // Создаем ссылку для скачивания
        const url = URL.createObjectURL(blob);
        const a = document.createElement('a');
        a.href = url;
        a.download = `sprites_${new Date().toISOString().slice(0, 10)}.json`;
        document.body.appendChild(a);
        a.click();
        document.body.removeChild(a);
        URL.revokeObjectURL(url);
        
    }

    // Генерация метаданных для экспорта
    generateMetadata() {
        const metadata = {
            totalSprites: this.spriteData.widths.length,
            totalBytes: this.spriteData.bitmaps.length,
            spriteInfo: []
        };

        for (let i = 0; i < metadata.totalSprites; i++) {
			const name = this.spriteData.names[i];
            const width = this.spriteData.widths[i];
            const height = this.spriteData.heights[i];
            const startIndex = this.spriteData.headers[i];
            const hasTransparency = this.spriteData.transparency[i];
            const bitsPerPixel = hasTransparency ? 2 : 1;
            const totalBytes = Math.ceil(width * height * bitsPerPixel / 8);
            
            metadata.spriteInfo.push({
                index: i,
				name: name,
                width: width,
                height: height,
                startByte: startIndex,
                hasTransparency: hasTransparency,
                bitsPerPixel: bitsPerPixel,
                totalBytes: totalBytes
            });
        }

        return metadata;
    }

    // Импорт данных из JSON
    importJSON(event) {
        const file = event.target.files[0];
        if (!file) return;

        const reader = new FileReader();
        reader.onload = (e) => {
            try {
                const jsonData = JSON.parse(e.target.result);
                this.parseImportedData(jsonData);
            } catch (error) {
                alert('Ошибка при чтении JSON файла: ' + error.message);
            }
        };
        reader.readAsText(file);
        
        // Сбрасываем input для возможности повторной загрузки того же файла
        event.target.value = '';
    }

    // Парсинг импортированных данных
    parseImportedData(jsonData) {
        // Проверяем версию и структуру
        if (!jsonData.data || !Array.isArray(jsonData.data.widths) || !Array.isArray(jsonData.data.bitmaps)) {
            throw new Error('Неверный формат JSON файла');
        }

        // Проверяем корректность данных
        if (jsonData.data.widths.length !== jsonData.data.heights.length ||
            jsonData.data.widths.length !== jsonData.data.headers.length ||
            jsonData.data.widths.length !== jsonData.data.transparency.length) {
            throw new Error('Некорректное количество элементов в массивах');
        }

        // Загружаем данные
        this.spriteData.widths = [...jsonData.data.widths];
        this.spriteData.heights = [...jsonData.data.heights];
        this.spriteData.headers = [...jsonData.data.headers];
        this.spriteData.transparency = [...jsonData.data.transparency];
        this.spriteData.bitmaps = [...jsonData.data.bitmaps];
		
		try{
			this.spriteData.names = [...jsonData.data.names];
		}catch {
			this.spriteData.names = Array(this.spriteData.widths.length).fill('');
		}

        // Обновляем интерфейс
        this.updateSpriteList();
        this.generateCode();
        
    }

    // Функция для предпросмотра JSON (дополнительно)
    previewJSON() {
        if (this.spriteData.widths.length === 0) {
            alert('Нет данных для предпросмотра');
            return;
        }

        const exportData = {
            version: '1.0',
            timestamp: new Date().toISOString(),
            description: 'Монохромные спрайты с поддержкой прозрачности',
            data: {
                widths: this.spriteData.widths,
                heights: this.spriteData.heights,
                headers: this.spriteData.headers,
                transparency: this.spriteData.transparency,
                bitmaps: this.spriteData.bitmaps
            },
            metadata: this.generateMetadata()
        };

        const jsonString = JSON.stringify(exportData, null, 2);
        
        // Показываем в окне кода
        document.getElementById('codeOutput').textContent = jsonString;
        
    }
    
    // Очистка всех спрайтов
    clearAllSprites() {
        if (confirm('Вы уверены, что хотите удалить все спрайты?')) {
			this.spriteData.names = [];
            this.spriteData.widths = [];
            this.spriteData.heights = [];
            this.spriteData.headers = [];
            this.spriteData.transparency = [];
            this.spriteData.bitmaps = [];
            this.updateSpriteList();
            this.generateCode();
        }
    }

    // Пересохранение выбранного спрайта
    resaveSprite(index) {
        // Сохраняем текущие размеры холста
        const currentWidth = this.width;
        const currentHeight = this.height;
        
        // Загружаем спрайт для редактирования
        this.loadSprite(index);
        
        document.getElementById('cancelResaveBtn').style.display = 'inline-block';
        
        // Даем пользователю возможность отредактировать
        if (confirm('Спрайт загружен для редактирования. Отредактируйте его и нажмите "Сохранить спрайт" когда закончите. Хотите продолжить?')) {
            // Сохраняем индекс для последующего обновления
            this.currentResaveIndex = index;
            
            // Меняем текст кнопки сохранения
            const saveButton = document.querySelector('button[onclick="saveSprite()"]');
            const originalText = saveButton.textContent;
            saveButton.textContent = 'Обновить спрайт';
            saveButton.style.background = '#27ae60';
            
            // Сохраняем оригинальный обработчик
            this.originalSaveHandler = saveButton.onclick;
            
            // Устанавливаем новый обработчик для пересохранения
            saveButton.onclick = () => this.finishResave();
            
            // Восстанавливаем оригинальный текст при выходе
            this.restoreSaveButton = () => {
                saveButton.textContent = originalText;
                saveButton.style.background = '';
                saveButton.onclick = this.originalSaveHandler;
            };
        } else {
            // Восстанавливаем оригинальные размеры если пользователь отменил
            this.width = currentWidth;
            this.height = currentHeight;
            this.createCanvas();
        }
    }

    // Завершение пересохранения
    finishResave() {
        if (this.currentResaveIndex === undefined) {
            alert('Ошибка: индекс пересохранения не установлен');
            return;
        }
        
        document.getElementById('cancelResaveBtn').style.display = 'none';
        
        const index = this.currentResaveIndex;
        const hasTransparency = this.checkTransparency();
        const newBytes = this.encodeSprite();
        
        // Получаем информацию о старом спрайте
		const oldName = this.spriteData.names[index];
        const oldWidth = this.spriteData.widths[index];
        const oldHeight = this.spriteData.heights[index];
        const oldStartIndex = this.spriteData.headers[index];
        const oldHasTransparency = this.spriteData.transparency[index];
        const oldBitsPerPixel = oldHasTransparency ? 2 : 1;
        const oldByteCount = Math.ceil(oldWidth * oldHeight * oldBitsPerPixel / 8);
        
        // Вычисляем размер нового спрайта
        const newBitsPerPixel = hasTransparency ? 2 : 1;
        const newByteCount = newBytes.length;
        const sizeDifference = newByteCount - oldByteCount;
        
        // Обновляем данные спрайта
		this.spriteData.names[index] = this.name;
		
        this.spriteData.widths[index] = this.width;
        this.spriteData.heights[index] = this.height;
        this.spriteData.transparency[index] = hasTransparency ? 1 : 0;
        
        // Заменяем байты в массиве
        this.spriteData.bitmaps.splice(oldStartIndex, oldByteCount, ...newBytes);
        
        // Обновляем индексы всех последующих спрайтов
        for (let i = index + 1; i < this.spriteData.headers.length; i++) {
            this.spriteData.headers[i] += sizeDifference;
        }
        
        // Обновляем интерфейс
        this.updateSpriteList();
        this.generateCode();
        this.restoreSaveButton();
        
        console.log(`Пересохранен спрайт ${index}: ${oldWidth}x${oldHeight} → ${this.width}x${this.height}, ${oldBitsPerPixel}-бит → ${newBitsPerPixel}-бит, байт: ${oldByteCount} → ${newByteCount}`);
        
        // Сбрасываем индекс пересохранения
        this.currentResaveIndex = undefined;
    }

    // Добавим также функцию отмены пересохранения
    cancelResave() {
        if (this.currentResaveIndex !== undefined) {
            this.restoreSaveButton();
            this.currentResaveIndex = undefined;
            
            // Скрываем кнопку отмены
            document.getElementById('cancelResaveBtn').style.display = 'none';
            
        }
    }

    // ... остальные методы (импорт изображения и т.д.) остаются без изменений ...
    // Импорт и конвертация изображения
    importImage(event) {
        const file = event.target.files[0];
        if (!file) return;

        // Проверяем тип файла
        if (!file.type.startsWith('image/')) {
            alert('Пожалуйста, выберите файл изображения');
            return;
        }

        const reader = new FileReader();
        reader.onload = (e) => {
            const img = new Image();
            img.onload = () => {
                this.processImportedImage(img);
            };
            img.onerror = () => {
                alert('Ошибка загрузки изображения');
            };
            img.src = e.target.result;
        };
        reader.readAsDataURL(file);
        
        // Сбрасываем input
        event.target.value = '';
    }

    // Обработка импортированного изображения
    processImportedImage(img) {
        // Создаем временный canvas для обработки
        const tempCanvas = document.createElement('canvas');
        const tempCtx = tempCanvas.getContext('2d');
        
        // Устанавливаем размеры canvas под размер изображения
        tempCanvas.width = img.width;
        tempCanvas.height = img.height;
        
		tempCtx.clearRect(0, 0, img.width, img.height);
		
        // Рисуем изображение
        tempCtx.drawImage(img, 0, 0);
        
        // Получаем данные пикселей
        const imageData = tempCtx.getImageData(0, 0, img.width, img.height);
        const data = imageData.data;
        
        // Создаем монохромную версию
        const monoCanvas = document.createElement('canvas');
        const monoCtx = monoCanvas.getContext('2d');
        monoCanvas.width = img.width;
        monoCanvas.height = img.height;
        
        const monoImageData = monoCtx.createImageData(img.width, img.height);
        const monoData = monoImageData.data;
        
        // Порог для бинаризации (можно настроить)
        const threshold = 128;
        
        for (let i = 0; i < data.length; i += 4) {
            const r = data[i];
            const g = data[i + 1];
            const b = data[i + 2];
            const a = data[i + 3];
            
            // Вычисляем яркость (формула NTSC)
            const brightness = 0.299 * r + 0.587 * g + 0.114 * b;
            
            // Определяем черный или белый пиксель
            const isBlack = brightness < threshold && a > 128;
			const isTR = a < 128;
            
            // Заполняем монохромное изображение
            monoData[i] = isBlack ? 0 : 255;     // R
            monoData[i + 1] = isBlack ? 0 : 255; // G
            monoData[i + 2] = isBlack ? 0 : 255; // B
            monoData[i + 3] = isTR ? 0 : 255;               // A
        }
        monoCtx.clearRect(0, 0, img.width, img.height);
        monoCtx.putImageData(monoImageData, 0, 0);
        
        // Показываем предпросмотр и настройки
        this.showImportPreview(monoCanvas, img.width, img.height);
    }

    // Показ предпросмотра и настроек импорта
    showImportPreview(monoCanvas, width, height) {
        // Создаем модальное окно
        const modal = document.createElement('div');
        modal.style.position = 'fixed';
        modal.style.top = '0';
        modal.style.left = '0';
        modal.style.width = '100%';
        modal.style.height = '100%';
        modal.style.backgroundColor = 'rgba(0, 0, 0, 0.8)';
        modal.style.display = 'flex';
        modal.style.justifyContent = 'center';
        modal.style.alignItems = 'center';
        modal.style.zIndex = '1000';
        
        modal.innerHTML = `
            <div style="background: white; padding: 20px; border-radius: 10px; max-width: 90%; max-height: 90%; overflow: auto;">
                <h3 style="margin-bottom: 15px;">Импорт изображения</h3>
                <div style="display: flex; gap: 20px; flex-wrap: wrap;">
                    <div>
                        <p style="margin-bottom: 10px;">Оригинал: ${width}x${height}</p>
                        <canvas id="importPreview" style="border: 2px solid #3498db; max-width: 300px;"></canvas>
                    </div>
                    <div>
                        <div style="margin-bottom: 15px;">
                            <label>Новый размер: </label>
                            <input type="number" id="importWidth" value="${width}" min="1" max="64" style="width: 60px;">
                            x
                            <input type="number" id="importHeight" value="${height}" min="1" max="64" style="width: 60px;">
                        </div>
                        <div style="margin-bottom: 15px;">
                            <label>Порог бинаризации: </label>
                            <input type="range" id="thresholdSlider" min="0" max="255" value="128" style="width: 150px;">
                            <span id="thresholdValue">128</span>
                        </div>
                        <div style="margin-bottom: 15px;">
                            <label>
                                <input type="checkbox" id="invertColors" onchange="spriteConverter.updateImportPreview()">
                                Инвертировать цвета
                            </label>
                        </div>
                        <div style="display: flex; gap: 10px;">
                            <button onclick="spriteConverter.confirmImport()" style="background: #27ae60;">Подтвердить</button>
                            <button onclick="spriteConverter.cancelImport()" style="background: #e74c3c;">Отмена</button>
                        </div>
                    </div>
                </div>
            </div>
        `;
        
        document.body.appendChild(modal);
        
        // Сохраняем ссылки на элементы
        this.importModal = modal;
        this.importPreviewCanvas = document.getElementById('importPreview');
        this.importMonoCanvas = monoCanvas;
        this.originalWidth = width;
        this.originalHeight = height;
        
        // Настраиваем предпросмотр
        this.setupImportPreview();
        
        // Настраиваем слайдер
        document.getElementById('thresholdSlider').addEventListener('input', (e) => {
            document.getElementById('thresholdValue').textContent = e.target.value;
            this.updateImportPreview();
        });
    }

    // Настройка предпросмотра импорта
    setupImportPreview() {
        const width = parseInt(document.getElementById('importWidth').value);
        const height = parseInt(document.getElementById('importHeight').value);
        
        this.importPreviewCanvas.width = width;
        this.importPreviewCanvas.height = height;
        
        const ctx = this.importPreviewCanvas.getContext('2d');
        
        // Масштабируем и рисуем монохромное изображение
        ctx.drawImage(
            this.importMonoCanvas,
            0, 0, this.originalWidth, this.originalHeight,
            0, 0, width, height
        );
        
        // Добавляем сетку для лучшей видимости
        this.drawImportGrid(ctx, width, height);
    }

    // Обновление предпросмотра с новыми настройками
    updateImportPreview() {
        const threshold = parseInt(document.getElementById('thresholdSlider').value);
        const invert = document.getElementById('invertColors').checked;
        const width = parseInt(document.getElementById('importWidth').value);
        const height = parseInt(document.getElementById('importHeight').value);
        
        // Обновляем монохромное изображение с новым порогом
        const tempCtx = this.importMonoCanvas.getContext('2d');
        const imageData = tempCtx.getImageData(0, 0, this.originalWidth, this.originalHeight);
        const data = imageData.data;
        
        for (let i = 0; i < data.length; i += 4) {
            const r = data[i];
            const g = data[i + 1];
            const b = data[i + 2];
            const a = data[i + 3];
            
            const brightness = 0.299 * r + 0.587 * g + 0.114 * b;
            let isBlack = brightness < threshold && a > 128;
            
            if (invert) {
                isBlack = !isBlack;
            }
            
            data[i] = isBlack ? 0 : 255;
            data[i + 1] = isBlack ? 0 : 255;
            data[i + 2] = isBlack ? 0 : 255;
        }
        
        tempCtx.putImageData(imageData, 0, 0);
        
        // Обновляем предпросмотр
        const ctx = this.importPreviewCanvas.getContext('2d');
        ctx.clearRect(0, 0, this.importPreviewCanvas.width, this.importPreviewCanvas.height);
        
        ctx.drawImage(
            this.importMonoCanvas,
            0, 0, this.originalWidth, this.originalHeight,
            0, 0, width, height
        );
        
        this.drawImportGrid(ctx, width, height);
    }

    // Рисование сетки на предпросмотре
    drawImportGrid(ctx, width, height) {
        ctx.strokeStyle = 'rgba(0, 0, 0, 0.2)';
        ctx.lineWidth = 1;
        
        for (let x = 0; x <= width; x++) {
            ctx.beginPath();
            ctx.moveTo(x, 0);
            ctx.lineTo(x, height);
            ctx.stroke();
        }
        
        for (let y = 0; y <= height; y++) {
            ctx.beginPath();
            ctx.moveTo(0, y);
            ctx.lineTo(width, y);
            ctx.stroke();
        }
    }

    // Подтверждение импорта
    confirmImport() {
        const width = parseInt(document.getElementById('importWidth').value);
        const height = parseInt(document.getElementById('importHeight').value);
        
        // Устанавливаем новые размеры
        document.getElementById('width').value = width;
        document.getElementById('height').value = height;
        this.width = width;
        this.height = height;
        
        // Создаем canvas нужного размера
        this.canvas.width = width * this.pixelSize;
        this.canvas.height = height * this.pixelSize;
        
        // Очищаем белым фоном
        this.ctx.fillStyle = 'white';
        this.ctx.fillRect(0, 0, this.canvas.width, this.canvas.height);
        
        // Создаем временный canvas для правильного масштабирования
        const tempCanvas = document.createElement('canvas');
        tempCanvas.width = width;
        tempCanvas.height = height;
        const tempCtx = tempCanvas.getContext('2d');
        
        // Масштабируем монохромное изображение до размеров сетки
		tempCtx.clearRect(0, 0, width, height);
        tempCtx.drawImage(
            this.importMonoCanvas,
            0, 0, this.originalWidth, this.originalHeight,
            0, 0, width, height
        );
        
        // Получаем пиксельные данные масштабированного изображения
        const scaledImageData = tempCtx.getImageData(0, 0, width, height);
        const data = scaledImageData.data;
        
        // Теперь рисуем на основном canvas с учетом pixelSize
        for (let y = 0; y < height; y++) {
            for (let x = 0; x < width; x++) {
                const index = (y * width + x) * 4;
                const r = data[index];
                const g = data[index + 1];
                const b = data[index + 2];
				const a = data[index + 3];
                
                // Определяем цвет пикселя (черный или белый)
                const isBlack = r === 0 && g === 0 && b === 0;
				const isTR = a === 0;
                
                if (isTR) {
                    this.drawTransparentPixel(x, y);
                } else if (isBlack) {
                    this.ctx.fillStyle = 'black';
                    this.ctx.fillRect(
                        x * this.pixelSize, 
                        y * this.pixelSize, 
                        this.pixelSize, 
                        this.pixelSize
                    );
                } else {
                    this.ctx.fillStyle = 'white';
                    this.ctx.fillRect(
                        x * this.pixelSize, 
                        y * this.pixelSize, 
                        this.pixelSize, 
                        this.pixelSize
                    );
                }
            }
        }
        
        // Добавляем сетку
        this.drawGrid();
        
        // Закрываем модальное окно
        this.cancelImport();
        
    }

    // Отмена импорта
    cancelImport() {
        if (this.importModal) {
            document.body.removeChild(this.importModal);
            this.importModal = null;
            this.importPreviewCanvas = null;
            this.importMonoCanvas = null;
        }
    }
    
    redrawGridOnly() {
        // Создаем временный canvas для хранения содержимого
        const tempCanvas = document.createElement('canvas');
        tempCanvas.width = this.canvas.width;
        tempCanvas.height = this.canvas.height;
        const tempCtx = tempCanvas.getContext('2d');
        
        // Копируем текущее содержимое
        tempCtx.drawImage(this.canvas, 0, 0);
        
        // Очищаем основной canvas и рисуем содержимое + сетку
        this.ctx.clearRect(0, 0, this.canvas.width, this.canvas.height);
        this.ctx.drawImage(tempCanvas, 0, 0);
        this.drawGrid();
    }
	
	// Методы для перемещения спрайтов с полным переносом данных
	moveSpriteUp(index) {
		if (index <= 0) return;
		
		// Меняем спрайты местами с полным переносом данных
		this.swapSprites(index, index - 1);
		
		// Обновляем интерфейс
		this.updateSpriteList();
		this.generateCode();
		
		console.log(`Спрайт ${index + 1} перемещен вверх`);
	}

	moveSpriteDown(index) {
		if (index >= this.spriteData.widths.length - 1) return;
		
		// Меняем спрайты местами с полным переносом данных
		this.swapSprites(index, index + 1);
		
		// Обновляем интерфейс
		this.updateSpriteList();
		this.generateCode();
		
		console.log(`Спрайт ${index + 1} перемещен вниз`);
	}
	
	moveSpriteTo(index){
		var res=prompt("Укажите номер спрайта:", index+1);
		if(res==undefined){
			return;
		}
		res=Number(res);
		if(isNaN(res)){
			alert("Допускается введение только чисел");
			return;
		}else{
			res=Math.round(res);
		}
		if(res<=0 || res>this.spriteData.widths.length){
			alert("Не входит в диапазон");
			return;
		}else if(res==index+1){
			return;
		}
		this.moveSprite(index, res-1)
	}
	
	moveSprite(index, toIndex){
		var kf_sm=toIndex>index?1:-1;
		for(var tkIndex=index; tkIndex!=toIndex; tkIndex+=kf_sm){
			this.swapSprites(tkIndex, tkIndex + kf_sm);
		}
		this.updateSpriteList();
		this.generateCode();
	}

	// Полный обмен спрайтов со всеми данными
	swapSprites(index1, index2) {
		if (index1 === index2) return;
		
		// 1. Сохраняем информацию о спрайтах
		const sprite1 = this.getSpriteData(index1);
		const sprite2 = this.getSpriteData(index2);
		
		// 2. Вычисляем новые позиции в bitmaps
		const spritesBefore = [];
		for (let i = 0; i < Math.min(index1, index2); i++) {
			spritesBefore.push(this.getSpriteData(i));
		}
		
		// 3. Собираем новый порядок спрайтов
		const newSprites = [];
		
		// Добавляем спрайты до изменяемого диапазона
		for (let i = 0; i < Math.min(index1, index2); i++) {
			newSprites.push(this.getSpriteData(i));
		}
		
		// Меняем местами два спрайта
		if (index1 < index2) {
			newSprites.push(sprite2); // Второй становится на место первого
			newSprites.push(sprite1); // Первый становится на место второго
		} else {
			newSprites.push(sprite1); // Первый становится на место второго
			newSprites.push(sprite2); // Второй становится на место первого
		}
		
		// Добавляем оставшиеся спрайты
		for (let i = Math.max(index1, index2) + 1; i < this.spriteData.widths.length; i++) {
			newSprites.push(this.getSpriteData(i));
		}
		
		// 4. Полностью перестраиваем данные
		this.rebuildAllData(newSprites);
	}

	// Получить все данные спрайта по индексу
	getSpriteData(index) {
		const name = this.spriteData.names[index];
		const width = this.spriteData.widths[index];
		const height = this.spriteData.heights[index];
		const hasTransparency = this.spriteData.transparency[index] === 1;
		const bitsPerPixel = hasTransparency ? 2 : 1;
		const totalBytes = Math.ceil(width * height * bitsPerPixel / 8);
		const startIndex = this.spriteData.headers[index];
		const bytes = this.spriteData.bitmaps.slice(startIndex, startIndex + totalBytes);
		
		return {
			name: name,
			width: width,
			height: height,
			hasTransparency: hasTransparency,
			bytes: bytes,
			totalBytes: totalBytes
		};
	}

	// Полная перестройка всех данных из массива спрайтов
	rebuildAllData(sprites) {
		const newData = {
			names: [],
			widths: [],
			heights: [],
			headers: [],
			transparency: [],
			bitmaps: []
		};
		
		let currentHeader = 0;
		
		for (let i = 0; i < sprites.length; i++) {
			const sprite = sprites[i];
			
			newData.names.push(sprite.name);
			newData.widths.push(sprite.width);
			newData.heights.push(sprite.height);
			newData.transparency.push(sprite.hasTransparency ? 1 : 0);
			newData.headers.push(currentHeader);
			
			// Добавляем байты спрайта
			newData.bitmaps.push(...sprite.bytes);
			currentHeader += sprite.bytes.length;
		}
		
		// Заменяем старые данные новыми
		this.spriteData = newData;
	}

	// Обновите метод deleteSprite чтобы он тоже использовал эту систему
	deleteSprite(index) {
		if (confirm(`Удалить спрайт ${index + 1}?`)) {
			// Получаем все спрайты
			const allSprites = [];
			for (let i = 0; i < this.spriteData.widths.length; i++) {
				allSprites.push(this.getSpriteData(i));
			}
			
			// Удаляем нужный спрайт
			allSprites.splice(index, 1);
			
			// Перестраиваем данные
			this.rebuildAllData(allSprites);
			
			// Обновляем интерфейс
			this.updateSpriteList();
			this.generateCode();
		}
	}
}

// Глобальный экземпляр
let spriteConverter;

// Функции для HTML атрибутов
function createCanvas() {
    spriteConverter.createCanvas();
}

// Функции для HTML атрибутов
function reName(name) {
    spriteConverter.reName(name);
}

function setColor(color) {
    spriteConverter.setColor(color);
}

function updatePixelSize() {
    spriteConverter.updatePixelSize();
}

function clearCanvas() {
    spriteConverter.clearCanvas();
}

function fillCanvas() {
    spriteConverter.fillCanvas();
}

function invertCanvas() {
    spriteConverter.invertCanvas();
}

function saveSprite() {
    if (spriteConverter.currentResaveIndex !== undefined) {
        alert('Сначала завершите или отмените пересохранение текущего спрайта');
        return;
    }
    spriteConverter.saveSprite();
}

function generateCode() {
    spriteConverter.generateCode();
}

function copyCode() {
    spriteConverter.copyCode();
}

// Инициализация при загрузке
window.onload = function() {
    spriteConverter = new SpriteConverter();
};

// Добавим обработчик изменения размеров в импорте
document.addEventListener('input', (e) => {
    if ((e.target.id === 'importWidth' || e.target.id === 'importHeight') && spriteConverter.importPreviewCanvas) {
        const width = parseInt(document.getElementById('importWidth').value);
        const height = parseInt(document.getElementById('importHeight').value);
        
        if (width > 0 && height > 0 && width <= 64 && height <= 64) {
            spriteConverter.importPreviewCanvas.width = width;
            spriteConverter.importPreviewCanvas.height = height;
            spriteConverter.updateImportPreview();
        }
    }
});