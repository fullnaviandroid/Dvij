
        // Глобальные переменные
        let sprites = [];
        let objects = []; // Только базовые объекты (ID 1-99)
        let currentMap = [];
        let mapWidth = 20;
        let mapHeight = 15;
        let cellSize = 16; // Размер клетки в пикселях
		let cellZoom = 2;
        let selectedObjectId = null; // Базовый ID выбранного объекта
        let selectedSpriteIndex = null;
        let drawMode = 'place';
        let isDrawing = false;
        let drawStart = null;
        let placementMode = 'normal'; // normal, game, static
		let types = [];

        // Инициализация
        document.addEventListener('DOMContentLoaded', function() {
            createMap();
            updateObjectsList();
            updateCurrentObjectInfo();
            
            // Инициализируем обработчики для рисования
            initDrawing();
            
            // Обработчик для режима размещения
            document.getElementById('placementMode').addEventListener('change', function() {
                placementMode = this.value;
                updateCurrentObjectInfo();
            });
            
            // Загружаем спрайты если есть в localStorage
            loadSpritesFromLocalStorage();
            // Загружаем объекты из localStorage
            loadObjectsFromLocalStorage();
            
            // Обновляем отображение размера клеток
            updateCellSizeDisplay();
        });

        // Изменение размера клеток
        function changeCellSize(delta) {
            cellSize = Math.max(8, Math.min(64, cellSize + delta));
            updateCellSizeDisplay();
            updateMapDisplay();
        }
		
		function changeCellZoom(delta) {
            cellZoom = Math.max(1, Math.min(8, cellZoom + delta));
            updateCellSizeDisplay();
            updateMapDisplay();
        }

        function updateCellSizeDisplay() {
            document.getElementById('cellSizeDisplay').textContent = cellSize + 'px';
			document.getElementById('cellZoomDisplay').textContent = cellZoom + 'x';
        }

        // Загрузка спрайтов из JSON файла
        function loadSprites() {
            const fileInput = document.getElementById('jsonFile');
            const file = fileInput.files[0];
            
            if (!file) {
                showStatus('Выберите JSON файл', 'error');
                return;
            }

            const reader = new FileReader();
            reader.onload = function(e) {
                try {
                    const data = JSON.parse(e.target.result);
                    parseSprites(data);
                    showStatus('Спрайты загружены успешно', 'success');
                    
                    // Сохраняем в localStorage
                    localStorage.setItem('sprites', JSON.stringify(sprites));
                    
                    // Обновляем отображение объектов
                    updateObjectsList();
                    updateMapDisplay();
                } catch (error) {
                    showStatus('Ошибка загрузки JSON: ' + error.message, 'error');
                }
            };
            reader.readAsText(file);
        }

        // Загрузка спрайтов из localStorage
        function loadSpritesFromLocalStorage() {
            const savedSprites = localStorage.getItem('sprites');
            if (savedSprites) {
                try {
                    sprites = JSON.parse(savedSprites);
                    updateSpritesList();
                    updateSpriteInfoDisplay();
                } catch (error) {
                    console.error('Ошибка загрузки спрайтов из localStorage:', error);
                }
            }
        }

        // Парсинг формата JSON спрайтов - ИСПРАВЛЕННАЯ ВЕРСИЯ
        function parseSprites(jsonData) {
            sprites = [];
            const bitmaps = jsonData.data.bitmaps;
            const spriteInfo = jsonData.metadata.spriteInfo;
            
            spriteInfo.forEach(info => {
                const startByte = info.startByte;
                const endByte = startByte + info.totalBytes;
				//if(info.bitsPerPixel==2){
				//	const spriteBitmap = bitmaps.slice(startByte, endByte).filter((element, index) => index % 2 === 0);
				//}else{
					const spriteBitmap = bitmaps.slice(startByte, endByte);
				//}
                
                // Создаем изображение из битов
                const imageData = createSpriteImage(spriteBitmap, info.width, info.height, info.bitsPerPixel);
                
                const sprite = {
                    index: info.index,
					name: info.name,
                    width: info.width,
                    height: info.height,
                    bitmap: spriteBitmap,
                    totalBytes: info.totalBytes,
                    hasTransparency: info.hasTransparency,
                    imageData: imageData, // Добавляем данные изображения
                    imageUrl: imageData.url // URL для отображения
                };
                sprites.push(sprite);
            });
            
            updateSpritesList();
            updateSpriteInfoDisplay();
        }

        // Создание изображения спрайта из битовых данных
        function createSpriteImage(bitmap, width, height, bitsPerPixel) {
            // Создаем canvas для рендеринга спрайта
            const canvas = document.createElement('canvas');
            canvas.width = width;
            canvas.height = height;
            const ctx = canvas.getContext('2d');
            
            // Создаем ImageData
            const imageData = ctx.createImageData(width, height);
            const data = imageData.data;
            
            // Конвертируем битовые данные
            let bitIndex = 0;
            for (let byte of bitmap) {
                for (let i = bitsPerPixel==1?7:6; i >= 0; i-=bitsPerPixel) {
                    if (bitIndex >= width * height) break;
                    
                    const bit = (byte >> i) & 1;
					const bitA = bitsPerPixel==1?1:(byte >> (i+1)) & 1;
                    const pixelIndex = bitIndex * 4;
                    
                    if (bit === 1) {
                        // Белый пиксель (видимый)
                        data[pixelIndex] = 0;     // R
                        data[pixelIndex + 1] = 0; // G
                        data[pixelIndex + 2] = 0; // B
                        data[pixelIndex + 3] = bitA===1?255:0; // A
                    } else {
                        // Черный пиксель (прозрачный)
                        data[pixelIndex] = 255;       // R
                        data[pixelIndex + 1] = 255;   // G
                        data[pixelIndex + 2] = 255;   // B
                        data[pixelIndex + 3] = bitA===1?255:0;;   // A (прозрачный)
                    }
                    
                    bitIndex++;
                }
            }
            
            // Заполняем оставшиеся пиксели (если битов меньше чем пикселей)
            while (bitIndex < width * height) {
                const pixelIndex = bitIndex * 4;
                data[pixelIndex] = 0;
                data[pixelIndex + 1] = 0;
                data[pixelIndex + 2] = 0;
                data[pixelIndex + 3] = 0;
                bitIndex++;
            }
            
            // Рисуем ImageData на canvas
            ctx.putImageData(imageData, 0, 0);
            
            // Создаем URL для изображения
            const url = canvas.toDataURL();
            
            return {
                canvas: canvas,
                ctx: ctx,
                imageData: imageData,
                url: url
            };
        }

        // Создание миниатюры спрайта
        function createSpriteThumbnail(sprite, maxSize = 64) {
            //const scale = Math.min(maxSize / Math.max(sprite.width, sprite.height), 1);
			const scale=1;
            const displayWidth = Math.max(8, Math.floor(sprite.width * scale));
            const displayHeight = Math.max(8, Math.floor(sprite.height * scale));
            
            const canvas = document.createElement('canvas');
            canvas.width = displayWidth;
            canvas.height = displayHeight;
            const ctx = canvas.getContext('2d');
            
            // Масштабируем спрайт
            ctx.imageSmoothingEnabled = false;
            ctx.drawImage(sprite.imageData.canvas, 0, 0, sprite.width, sprite.height, 0, 0, displayWidth, displayHeight);
            
            return canvas.toDataURL();
        }

        // Отображение информации о спрайтах
        function updateSpriteInfoDisplay() {
            const spriteInfoDiv = document.getElementById('spriteInfo');
            if (sprites.length > 0) {
                spriteInfoDiv.innerHTML = `
                    <div style="background:#444; padding:10px; border-radius:4px;">
                        <p><strong>Загружено спрайтов:</strong> ${sprites.length}</p>
                        <p><strong>Всего байт:</strong> ${sprites.reduce((sum, s) => sum + s.totalBytes, 0)}</p>
                    </div>
                `;
            }
        }

        // Обновление списка спрайтов в виде плитки - ИСПРАВЛЕННАЯ ВЕРСИЯ
        function updateSpritesList() {
            const spritesList = document.getElementById('spritesList');
            spritesList.innerHTML = '';
            
            if (sprites.length === 0) {
                spritesList.innerHTML = '<p style="color:#aaa; text-align:center; grid-column:1/-1;">Нет загруженных спрайтов</p>';
                return;
            }
            
            sprites.forEach((sprite, index) => {
                const tile = document.createElement('div');
                tile.className = 'sprite-tile';
                tile.classList.toggle('selected', index === selectedSpriteIndex);
                tile.onclick = () => selectSprite(index);
                
                // Создаем миниатюру
                const thumbnailUrl = createSpriteThumbnail(sprite, 48);
                
                tile.innerHTML = `
                    <div class="sprite-index">#${index}</div>
                    <img src="${thumbnailUrl}" 
                         class="sprite-preview" 
                         style="${sprite.width>=sprite.height?'width:48px;':'height:48px;'}"
                         alt="Спрайт ${index}">
                    <div class="sprite-info">
                        ${sprite.width}×${sprite.height}<br>
                        ${sprite.totalBytes} байт
                    </div>
                `;
                spritesList.appendChild(tile);
            });
        }

        // Выбор спрайта
        function selectSprite(index) {
            selectedSpriteIndex = index;
            const tiles = document.querySelectorAll('#spritesList .sprite-tile');
            tiles.forEach((tile, i) => {
                tile.classList.toggle('selected', i === index);
            });
        }

        // Добавление объекта (только базовые ID 1-99)
        function addObject() {
            const objId = parseInt(document.getElementById('objId').value);
            const objType = parseInt(document.getElementById('objType').value);
            const layer = parseInt(document.getElementById('layer').value);
            const repeatX = parseInt(document.getElementById('repeatX').value);
            const repeatY = parseInt(document.getElementById('repeatY').value);
			const objName = document.getElementById('objName').value;
            
            if (objId < 1 || objId > 99) {
                showStatus('Базовый ID объекта должен быть от 1 до 99', 'error');
                return;
            }
            
            if (selectedSpriteIndex === null) {
                showStatus('Выберите спрайт', 'error');
                return;
            }
            
            // Рассчитываем параметр рендеринга
            const renderParam = (layer & 0x3) | ((repeatX & 0x7) << 2) | ((repeatY & 0x7) << 5);
            
            const newObject = {
                id: objId,
				name: objName,
                spriteIndex: selectedSpriteIndex,
                type: objType,
                render: renderParam,
                layer: layer,
                repeatX: repeatX,
                repeatY: repeatY
            };
            
            // Проверяем, не существует ли уже объект с таким ID
            const existingIndex = objects.findIndex(obj => obj.id === objId);
            if (existingIndex !== -1) {
                if (confirm(`Объект с ID ${objId} уже существует. Заменить?`)) {
                    objects[existingIndex] = newObject;
                } else {
                    return;
                }
            } else {
                objects.push(newObject);
            }
            
            objects.sort((a, b) => a.id - b.id);
            updateObjectsList();
            showStatus('Базовый объект добавлен (ID ' + objId + ')', 'success');
            
            // Сохраняем в localStorage
            saveObjectsToLocalStorage();
        }

        // Обновление объекта
        function updateObject() {
            if (selectedObjectId === null) {
                showStatus('Выберите объект для обновления', 'error');
                return;
            }
            
            const objType = parseInt(document.getElementById('objType').value);
            const layer = parseInt(document.getElementById('layer').value);
            const repeatX = parseInt(document.getElementById('repeatX').value);
            const repeatY = parseInt(document.getElementById('repeatY').value);
			const objName = document.getElementById('objName').value;
            
            const renderParam = (layer & 0x3) | ((repeatX & 0x7) << 2) | ((repeatY & 0x7) << 5);
            
            const objIndex = objects.findIndex(obj => obj.id === selectedObjectId);
            if (objIndex !== -1) {
				objects[objIndex].name = objName;
                objects[objIndex].type = objType;
                objects[objIndex].render = renderParam;
                objects[objIndex].layer = layer;
                objects[objIndex].repeatX = repeatX;
                objects[objIndex].repeatY = repeatY;
                
                if (selectedSpriteIndex !== null) {
                    objects[objIndex].spriteIndex = selectedSpriteIndex;
                }
                
                updateObjectsList();
                showStatus('Объект обновлен', 'success');
                
                // Сохраняем в localStorage
                saveObjectsToLocalStorage();
            }
        }

        // Сохранение объектов в localStorage
        function saveObjectsToLocalStorage() {
            localStorage.setItem('objects', JSON.stringify(objects));
        }

        // Загрузка объектов из localStorage
        function loadObjectsFromLocalStorage() {
            const savedObjects = localStorage.getItem('objects');
            if (savedObjects) {
                try {
                    objects = JSON.parse(savedObjects);
                    updateObjectsList();
                } catch (error) {
                    console.error('Ошибка загрузки объектов из localStorage:', error);
                }
            }
        }

        // Импорт объектов из JSON
        function importObjectsJSON() {
            const input = document.createElement('input');
            input.type = 'file';
            input.accept = '.json';
            
            input.onchange = function(e) {
                const file = e.target.files[0];
                if (!file) return;
                
                const reader = new FileReader();
                reader.onload = function(e) {
                    try {
                        const data = JSON.parse(e.target.result);
                        
                        // Проверяем формат
                        //if (!Array.isArray(data)) {
                        //    showStatus('Неверный формат JSON: ожидается массив объектов', 'error');
                        //    return;
                        //}
						const objs = (data.objects == undefined)?data:data.objects;
						const tps = (data.types == undefined)?[]:data.types;
                        // Проверяем структуру объектов
                        const validObjects = objs.filter(obj => 
                            obj && 
                            typeof obj.id === 'number' &&
                            typeof obj.spriteIndex === 'number' &&
                            typeof obj.type === 'number' &&
                            typeof obj.render === 'number'
                        );
						
						const validTypes = tps.filter(typ => 
                            typ && 
                            typeof typ.id === 'number' &&
                            typeof typ.name === 'string'
                        );
                        
                        objects = validObjects;
						types = validTypes;
                        updateObjectsList();
						updateTypesList();
                        showStatus(`Импортировано ${validObjects.length} объектов`, 'success');
                        
                        // Сохраняем в localStorage
                        saveObjectsToLocalStorage();
                        
                        // Показываем JSON в соответствующей вкладке
                        showTab('objects-json');
                        document.getElementById('objectsJSONOutput').textContent = JSON.stringify(objects, null, 2);
                        
                    } catch (error) {
                        showStatus('Ошибка загрузки JSON: ' + error.message, 'error');
                    }
                };
                reader.readAsText(file);
            };
            
            input.click();
        }

        // Экспорт объектов в JSON файл
        function exportObjectsJSON() {
            if (objects.length === 0) {
                showStatus('Нет объектов для экспорта', 'error');
                return;
            }
            
            const dataStr = JSON.stringify({"objects":objects, "types":types}, null, 2);
            const dataBlob = new Blob([dataStr], {type: 'application/json'});
            
            const url = URL.createObjectURL(dataBlob);
            const link = document.createElement('a');
            link.href = url;
            link.download = 'game_objects.json';
            link.click();
            
            URL.revokeObjectURL(url);
            showStatus('Объекты экспортированы в JSON файл', 'success');
        }

        // Экспорт объектов в JSON для отображения
        function exportObjectsJSONForDownload() {
            if (objects.length === 0) {
                showStatus('Нет объектов для экспорта', 'error');
                return;
            }
            
            const jsonOutput = JSON.stringify(objects, null, 2);
            document.getElementById('objectsJSONOutput').textContent = jsonOutput;
            showStatus('JSON объектов сгенерирован', 'success');
        }

        // Импорт карты из JSON
        function importMapJSON() {
            const input = document.createElement('input');
            input.type = 'file';
            input.accept = '.json';
            
            input.onchange = function(e) {
                const file = e.target.files[0];
                if (!file) return;
                
                const reader = new FileReader();
                reader.onload = function(e) {
                    try {
                        const data = JSON.parse(e.target.result);
                        
                        // Проверяем формат
                        if (!data.map || !Array.isArray(data.map) || !data.width || !data.height) {
                            showStatus('Неверный формат JSON: ожидается объект с map, width и height', 'error');
                            return;
                        }
                        
                        // Устанавливаем размер карты
                        mapWidth = data.width;
                        mapHeight = data.height;
                        document.getElementById('mapWidth').value = mapWidth;
                        document.getElementById('mapHeight').value = mapHeight;
                        
                        // Преобразуем 1D массив обратно в 2D
                        currentMap = [];
                        for (let y = 0; y < mapHeight; y++) {
                            currentMap[y] = [];
                            for (let x = 0; x < mapWidth; x++) {
                                const index = y * mapWidth + x;
                                currentMap[y][x] = data.map[index] || 0;
                            }
                        }
                        
                        updateMapDisplay();
                        showStatus(`Карта импортирована: ${mapWidth}×${mapHeight}`, 'success');
                        
                        // Показываем JSON в соответствующей вкладке
                        showTab('map-json');
                        document.getElementById('mapJSONOutput').textContent = JSON.stringify({
                            width: mapWidth,
                            height: mapHeight,
                            map: flattenMap()
                        }, null, 2);
                        
                    } catch (error) {
                        showStatus('Ошибка загрузки JSON: ' + error.message, 'error');
                    }
                };
                reader.readAsText(file);
            };
            
            input.click();
        }

        // Экспорт карты в JSON файл
        function exportMapJSON() {
            if (currentMap.length === 0) {
                showStatus('Карта не создана', 'error');
                return;
            }
            
            const mapData = {
                width: mapWidth,
                height: mapHeight,
                map: flattenMap()
            };
            
            const dataStr = JSON.stringify(mapData, null, 2);
            const dataBlob = new Blob([dataStr], {type: 'application/json'});
            
            const url = URL.createObjectURL(dataBlob);
            const link = document.createElement('a');
            link.href = url;
            link.download = 'game_map.json';
            link.click();
            
            URL.revokeObjectURL(url);
            showStatus('Карта экспортирована в JSON файл', 'success');
        }

        // Экспорт карты в JSON для отображения
        function exportMapJSONForDownload() {
            if (currentMap.length === 0) {
                showStatus('Карта не создана', 'error');
                return;
            }
            
            const mapData = {
                width: mapWidth,
                height: mapHeight,
                map: flattenMap()
            };
            
            const jsonOutput = JSON.stringify(mapData, null, 2);
            document.getElementById('mapJSONOutput').textContent = jsonOutput;
            showStatus('JSON карты сгенерирован', 'success');
        }

        // Преобразование 2D карты в 1D массив
        function flattenMap() {
            const flatMap = [];
            for (let y = 0; y < mapHeight; y++) {
                for (let x = 0; x < mapWidth; x++) {
                    flatMap.push(currentMap[y][x]);
                }
            }
            return flatMap;
        }

        // Получение URL спрайта для объекта на карте
        function getSpriteUrlForMapCell(cellValue) {
            if (cellValue === 0) return null;
            
            // Определяем базовый ID
            let baseId = cellValue;
            if (cellValue >= 101 && cellValue <= 199) {
                baseId = cellValue - 100;
            } else if (cellValue >= 201 && cellValue <= 255) {
                baseId = cellValue - 200;
            }
            
            // Находим объект
            const obj = objects.find(o => o.id === baseId);
            if (!obj || !sprites[obj.spriteIndex]) return null;
            
            // Получаем спрайт и создаем миниатюру
            const sprite = sprites[obj.spriteIndex];
            return createSpriteThumbnail(sprite, cellSize - 2);
        }
		
		// Получение URL спрайта для объекта на карте
        function getSpriteForMapCell(cellValue) {
            if (cellValue === 0) return null;
            
            // Определяем базовый ID
            let baseId = cellValue;
            if (cellValue >= 101 && cellValue <= 199) {
                baseId = cellValue - 100;
            } else if (cellValue >= 201 && cellValue <= 255) {
                baseId = cellValue - 200;
            }
            
            // Находим объект
            const obj = objects.find(o => o.id === baseId);
            if (!obj || !sprites[obj.spriteIndex]) return null;
            
            // Получаем спрайт и создаем миниатюру
            return sprites[obj.spriteIndex];
        }

        // Очистка всех объектов
        function clearObjects() {
            if (confirm('Удалить все объекты?')) {
                objects = [];
                selectedObjectId = null;
                updateObjectsList();
                showStatus('Все объекты удалены', 'success');
                
                // Удаляем из localStorage
                localStorage.removeItem('objects');
            }
        }

        // Обновление списка объектов - ИСПРАВЛЕННАЯ ВЕРСИЯ С ОТОБРАЖЕНИЕМ СПРАЙТОВ
        function updateObjectsList() {
            const objectsList = document.getElementById('objectsList');
            objectsList.innerHTML = '';
            
            if (objects.length === 0) {
                objectsList.innerHTML = '<p style="color:#aaa; text-align:center;">Нет объектов</p>';
                return;
            }
            
            objects.forEach(obj => {
                const objDiv = document.createElement('div');
                objDiv.className = 'object-item';
                objDiv.classList.toggle('selected', obj.id === selectedObjectId);
                objDiv.onclick = () => selectObject(obj.id);
                
                const sprite = sprites[obj.spriteIndex];
                const spriteSize = sprite ? `${sprite.width}×${sprite.height}` : '?×?';
                
                // Получаем миниатюру спрайта
                let spriteThumbnail = '';
                if (sprite && sprite.imageUrl) {
                    spriteThumbnail = createSpriteThumbnail(sprite, 32);
                }
                
                objDiv.innerHTML = `
                    <div class="object-preview">
                        ${spriteThumbnail ? 
                            `<img src="${spriteThumbnail}" class="object-sprite-preview" alt="Спрайт ${obj.spriteIndex}">` : 
                            `<div class="object-sprite-preview" style="background:#666; display:flex; align-items:center; justify-content:center;">
                                <span style="font-size:0.8em; color:#aaa;">?</span>
                            </div>`
                        }
                        <div class="object-info">
                            <div style="display:flex; justify-content:space-between;">
                                <div><strong>ID: ${obj.id}</strong> <span style="color:#4caf50;">(Базовый)</span></div>
                                <div style="font-size:0.8em; color:#aaa;">Спрайт: #${obj.spriteIndex}</div>
                            </div>
							<div style="font-size:0.8em; margin-top:3px;">
                                Псевдоним: ${obj.name}
                            </div>
                            <div style="font-size:0.8em; margin-top:3px;">
                                Тип: ${obj.type} (${getTypeName(obj.type)})
                            </div>
                            <div style="font-size:0.7em; color:#aaa; margin-top:2px;">
                                На карте: <span style="color:#4caf50">${obj.id}</span> / 
                                <span style="color:#2196f3">${obj.id + 100}</span> / 
                                <span style="color:#ff9800">${obj.id + 200}</span>
                            </div>
                        </div>
                    </div>
                    <button onclick="deleteObject(${obj.id}); event.stopPropagation();" class="delete" style="padding:2px 8px;">×</button>
                `;
                objectsList.appendChild(objDiv);
            });
        }
		
		function updateTypesList(){
			const typesList = document.getElementById('objType');
			let oldValue=parseInt(typesList.value);
			let oldValDel=true;
			typesList.innerHTML="";
			for(let i=0; i<types.length; i++){
				if(oldValue==types[i].id){
					oldValDel=false;
				}
				const elType = document.createElement('option');
				elType.value=types[i].id;
				elType.innerText=types[i].name+" - ("+types[i].id+")";
				typesList.appendChild(elType);
			}
			if(oldValDel){
				typesList.value=types.length==0?"":types[0].id;
			}else{
				typesList.value="";
			}
		}
        // Выбор объекта
        function selectObject(id) {
            selectedObjectId = id;
            const obj = objects.find(o => o.id === id);
            if (obj) {
                document.getElementById('objId').value = obj.id;
				document.getElementById('objName').value = obj.name==undefined?"":obj.name;
                document.getElementById('objType').value = obj.type;
                document.getElementById('layer').value = obj.layer;
                document.getElementById('repeatX').value = obj.repeatX;
                document.getElementById('repeatY').value = obj.repeatY;
                selectSprite(obj.spriteIndex);
            }
            updateObjectsList();
            updateCurrentObjectInfo();
        }
		
		function addType(){
			const idType = document.getElementById('idType');
			const nameType = document.getElementById('nameType');
			types.push({'id':parseInt(idType.value), 'name':nameType.value});
			types=types.sort((a,b) => a.id-b.id);
			updateTypesList();
			 document.getElementById('objType').value=idType.value;
		}
		
		function removeType(){
			const typesList = document.getElementById('objType');
			let typeValue=parseInt(typesList.value);
			types=types.filter((type) => type.id !== typeValue);
			updateTypesList();
		}
		
        // Удаление объекта
        function deleteObject(id) {
            if (confirm(`Удалить объект с ID ${id}?`)) {
                objects = objects.filter(obj => obj.id !== id);
                if (selectedObjectId === id) {
                    selectedObjectId = null;
                }
                updateObjectsList();
                showStatus('Объект удален', 'success');
                
                // Сохраняем в localStorage
                saveObjectsToLocalStorage();
            }
        }

        // Инициализация рисования
        function initDrawing() {
            document.getElementById('drawMode').addEventListener('change', function() {
                drawMode = this.value;
                updateDrawInfo();
            });
            
            const mapContainer = document.getElementById('mapContainer');
            mapContainer.addEventListener('mousedown', startDrawing);
            mapContainer.addEventListener('mousemove', handleDrawing);
            mapContainer.addEventListener('mouseup', stopDrawing);
            mapContainer.addEventListener('mouseleave', stopDrawing);
            
            updateDrawInfo();
        }

        function startDrawing(e) {
            if (e.button !== 0) return;
            const coords = getMapCoordinates(e);
            if (!coords) return;
            isDrawing = true;
            drawStart = {x: coords.x, y: coords.y};
            handleMapClick(coords.x, coords.y);
        }

        function handleDrawing(e) {
            if (!isDrawing) return;
            const coords = getMapCoordinates(e);
            if (!coords) return;
            if (drawMode === 'rect' || drawMode === 'line') {
                updateDrawPreview(coords.x, coords.y);
            } else {
                handleMapClick(coords.x, coords.y);
            }
        }

        function stopDrawing() {
            if (isDrawing && drawMode === 'rect' && drawStart) {
                const cells = document.querySelectorAll('.map-cell.draw-preview');
                cells.forEach(cell => {
                    const x = parseInt(cell.dataset.x);
                    const y = parseInt(cell.dataset.y);
                    handleMapClick(x, y);
                });
            }
            isDrawing = false;
            drawStart = null;
            clearDrawPreview();
            updateMapDisplay();
        }

        function getMapCoordinates(e) {
            const mapDisplay = document.getElementById('mapDisplay');
            const rect = mapDisplay.getBoundingClientRect();
            const x = Math.floor((e.clientX - rect.left) / (cellSize*cellZoom));
            const y = Math.floor((e.clientY - rect.top) / (cellSize*cellZoom));
            if (x >= 0 && x < mapWidth && y >= 0 && y < mapHeight) {
                return {x, y};
            }
            return null;
        }

        function updateDrawPreview(x, y) {
            clearDrawPreview();
            // Упрощенная реализация для предпросмотра
        }

        function clearDrawPreview() {
            document.querySelectorAll('.draw-preview').forEach(cell => {
                cell.classList.remove('draw-preview');
                cell.style.backgroundColor = '';
                cell.style.opacity = '';
            });
        }

        function updateDrawInfo() {
            const drawInfo = document.getElementById('drawInfo');
            let info = '';
            switch(drawMode) {
                case 'place': info = 'Клик - разместить объект, Перетаскивание - рисовать'; break;
                case 'erase': info = 'Клик - стереть объект, Перетаскивание - стирать область'; break;
                case 'fill': info = 'Клик - залить всю карту выбранным объектом'; break;
                case 'rect': info = 'Перетаскивание - нарисовать прямоугольник'; break;
                case 'line': info = 'Перетаскивание - нарисовать линию'; break;
            }
            drawInfo.textContent = info;
        }

        // Создание карты
        function createMap() {
            mapWidth = parseInt(document.getElementById('mapWidth').value) || 20;
            mapHeight = parseInt(document.getElementById('mapHeight').value) || 15;
            
            currentMap = [];
            for (let y = 0; y < mapHeight; y++) {
                currentMap[y] = [];
                for (let x = 0; x < mapWidth; x++) {
                    currentMap[y][x] = 0;
                }
            }
            
            updateMapDisplay();
            showStatus(`Карта создана: ${mapWidth}×${mapHeight}`, 'success');
        }

        // Очистка карты
        function clearMap() {
            if (confirm('Очистить всю карту?')) {
                for (let y = 0; y < mapHeight; y++) {
                    for (let x = 0; x < mapWidth; x++) {
                        currentMap[y][x] = 0;
                    }
                }
                updateMapDisplay();
                showStatus('Карта очищена', 'success');
            }
        }

        // Обновление отображения карты - ИСПРАВЛЕННАЯ ВЕРСИЯ С ОТОБРАЖЕНИЕМ СПРАЙТОВ
        function updateMapDisplay() {
            const mapDisplay = document.getElementById('mapDisplay');
            const mapContainer = document.getElementById('mapContainer');
            
            const containerWidth = Math.min(mapWidth * (cellSize*cellZoom), 1200);
            //mapContainer.style.width = `${containerWidth}px`;
            mapContainer.style.height = `${(mapHeight+1) * (cellSize*cellZoom)}px`;
            
            mapDisplay.className = 'map-grid';
            mapDisplay.style.gridTemplateColumns = `repeat(${mapWidth}, ${(cellSize*cellZoom)}px)`;
            
            mapDisplay.innerHTML = '';
            
            for (let y = 0; y < mapHeight; y++) {
                for (let x = 0; x < mapWidth; x++) {
                    const cell = document.createElement('div');
                    cell.className = 'map-cell';
                    cell.dataset.x = x;
                    cell.dataset.y = y;
                    cell.style.width = `${(cellSize*cellZoom)}px`;
                    cell.style.height = `${(cellSize*cellZoom)}px`;
                    cell.innerHTML=(x+1)+"."+(y+1);
					cell.style.zIndex="1000";
					cell.style.position="relative";
					cell.style.position.overflow="visible";
                    const cellValue = currentMap[y][x];
                    
                    if (cellValue === 0) {
                        cell.classList.add('empty');
                        //cell.style.backgroundColor = '#333';
                    } else {
                        cell.classList.remove('empty');
                        
                        // Определяем цвет границы в зависимости от типа
                        if (cellValue >= 101 && cellValue <= 199) {
                            cell.style.borderColor = '#2196f3';
                        } else if (cellValue >= 201 && cellValue <= 255) {
                            cell.style.borderColor = '#ff9800';
                        } else {
                            cell.style.borderColor = '#4caf50';
                        }
                        
                        // Получаем URL спрайта
                        const sprite = getSpriteForMapCell(cellValue);
						const spriteUrl = createSpriteThumbnail(sprite, cellSize - 2);
						let baseId = cellValue;
						if (cellValue >= 101 && cellValue <= 199) baseId = cellValue - 100;
						if (cellValue >= 201 && cellValue <= 255) baseId = cellValue - 200;
						
						const obj = objects.find(o => o.id === baseId);
                        if (spriteUrl) {
							const cellIMG=document.createElement('div');
                            cellIMG.style.backgroundImage = `url(${spriteUrl})`;
                            cellIMG.style.backgroundSize = `${sprite.width*cellZoom}px ${sprite.height*cellZoom}px`;
                            cellIMG.style.backgroundRepeat = 'repeat';
							cellIMG.style.backgroundPosition = 'left top';
                            cellIMG.style.zIndex="999";
							cellIMG.style.position="absolute";
							cellIMG.style.left="-1px";
							cellIMG.style.top="-1px";
							cellIMG.style.width = `${(sprite.width*cellZoom)*(1+obj.repeatX)}px`;
							cellIMG.style.height = `${(sprite.height*cellZoom)*(1+obj.repeatY)}px`;
							cell.appendChild(cellIMG);
							
							const cellBord=document.createElement('div');
							cellBord.style.zIndex="1001";
							cellBord.style.position="absolute";
							cellBord.style.left="-1px";
							cellBord.style.top="-1px";
							cellBord.style.width = `${(cellSize*cellZoom)}px`;
							cellBord.style.height = `${(cellSize*cellZoom)}px`;
							cellBord.style.border="1px solid";
							cellBord.style.borderColor=cell.style.borderColor;
							cell.appendChild(cellBord);
                        } else {
                            // Если нет спрайта, показываем цвет по типу
                            //let baseId = cellValue;
                            //if (cellValue >= 101 && cellValue <= 199) baseId = cellValue - 100;
                            //if (cellValue >= 201 && cellValue <= 255) baseId = cellValue - 200;
                            
                            //cell.style.backgroundColor = obj ? getColorByType(obj.type) : '#9c27b0';
                            cell.innerHTML = `<div class="cell-info">${cellValue}</div>`;
                        }
                    }
                    
                    cell.onclick = () => handleMapClick(x, y);
                    cell.onmouseover = (e) => {
                        if (e.buttons === 1) {
                            handleMapClick(x, y);
                        }
                    };
                    
                    mapDisplay.appendChild(cell);
                }
            }
        }

        // Обработка клика по карте
        function handleMapClick(x, y) {
            if (x < 0 || x >= mapWidth || y < 0 || y >= mapHeight) return;
            
            switch (drawMode) {
                case 'place':
                    if (selectedObjectId === null) {
                        showStatus('Выберите объект для размещения', 'error');
                        return;
                    }
                    
                    let mapId = selectedObjectId;
                    switch(placementMode) {
                        case 'game':
                            mapId = selectedObjectId + 100;
                            break;
                        case 'static':
                            mapId = selectedObjectId + 200;
                            break;
                    }
                    
                    currentMap[y][x] = mapId;
                    break;
                    
                case 'erase':
                    currentMap[y][x] = 0;
                    break;
                    
                case 'fill':
                    if (selectedObjectId !== null) {
                        let mapId = selectedObjectId;
                        switch(placementMode) {
                            case 'game':
                                mapId = selectedObjectId + 100;
                                break;
                            case 'static':
                                mapId = selectedObjectId + 200;
                                break;
                        }
                        
                        for (let i = 0; i < mapHeight; i++) {
                            for (let j = 0; j < mapWidth; j++) {
                                currentMap[i][j] = mapId;
                            }
                        }
                    }
                    break;
                    
                case 'rect':
                case 'line':
                    return;
            }
            
            updateMapDisplay();
        }

        // Получение цвета по типу объекта
        function getColorByType(type) {
            const colors = {
                0: '#78909c',
                1: '#8d6e63',
                2: '#e53935',
                3: '#ffb300',
                4: '#1e88e5',
                5: '#5e35b1'
            };
            return colors[type] || '#9c27b0';
        }

        function getTypeName(type) {
            const names = {
                0: 'Фон/декор',
                1: 'Платформа/земля',
                2: 'Враги',
                3: 'Бонусы',
                4: 'Игрок',
                5: 'Препятствия'
            };
            return names[type] || 'Неизвестно';
        }
		
		function getTypeName(typeId, namespase){
			res=types.find((element, index, array)=>element.id==typeId);
			if(res==undefined){
				return typeId;
			}else{
				if(namespase){
					return "tp::"+res.name;
				}else{
					return res.name;
				}
			}
		}
		
        // Обновление информации о текущем объекте - ИСПРАВЛЕННАЯ ВЕРСИЯ
        function updateCurrentObjectInfo() {
            const infoDiv = document.getElementById('currentObjectInfo');
            
            if (selectedObjectId === null) {
                infoDiv.innerHTML = '<p style="color:#ff9800;">Выберите объект из списка</p>';
                return;
            }
            
            const obj = objects.find(o => o.id === selectedObjectId);
            if (!obj) {
                infoDiv.innerHTML = '<p style="color:#f44336;">Объект не найден</p>';
                return;
            }
            
            const sprite = sprites[obj.spriteIndex];
            const spriteSize = sprite ? `${sprite.width}×${sprite.height}` : '?×?';
            
            // Получаем миниатюру спрайта
            let spriteThumbnail = '';
            if (sprite && sprite.imageUrl) {
                spriteThumbnail = createSpriteThumbnail(sprite, 60);
            }
            
            let mapId = selectedObjectId;
            let mapIdText = `${selectedObjectId}`;
            
            if (placementMode === 'game') {
                mapId = selectedObjectId + 100;
                mapIdText = `${selectedObjectId}+100 = ${mapId}`;
            } else if (placementMode === 'static') {
                mapId = selectedObjectId + 200;
                mapIdText = `${selectedObjectId}+200 = ${mapId}`;
            }
            
            infoDiv.innerHTML = `
                <div style="display:flex; align-items:center; gap:15px; background:#444; padding:15px; border-radius:6px;">
                    ${spriteThumbnail ? 
                        `<img src="${spriteThumbnail}" style="width:60px; height:60px; border:2px solid ${getColorByType(obj.type)}; border-radius:6px;" alt="Спрайт">` :
                        `<div style="width:60px; height:60px; background:${getColorByType(obj.type)}; border-radius:6px; display:flex; align-items:center; justify-content:center; font-weight:bold;">
                            ID ${selectedObjectId}
                        </div>`
                    }
                    <div style="flex-grow:1;">
                        <div style="display:grid; grid-template-columns:repeat(2,1fr); gap:5px;">
                            <div><strong>Тип:</strong> ${obj.type} (${getTypeName(obj.type)})</div>
                            <div><strong>Спрайт:</strong> #${obj.spriteIndex} (${spriteSize})</div>
                            <div><strong>На карте:</strong> ${mapIdText}</div>
                            <div><strong>Рендер:</strong> ${obj.render}</div>
                        </div>
                        <div style="margin-top:5px; font-size:0.9em; color:#aaa;">
                            Слой: ${obj.layer}, Повтор X: ${obj.repeatX}, Повтор Y: ${obj.repeatY}
                        </div>
                    </div>
                </div>
            `;
        }

        // Экспорт объектов в C++ формат
        function exportObjectsCpp() {
            if (objects.length === 0) {
                showStatus('Нет объектов для экспорта', 'error');
                return;
            }
            
            const sortedObjects = [...objects].sort((a, b) => a.id - b.id);
            const objectTypes = [];
            let nameSpacesObj = "namespace obj {\n  ";
			let perviy=true;
            sortedObjects.forEach(obj => {
				nameStrite=sprites[obj.spriteIndex].name
                objectTypes.push(((nameStrite=="" || nameStrite==undefined)?(obj.spriteIndex+1):("spr::"+nameStrite))+", "+getTypeName(obj.type, true)+", "+obj.render);
				if(obj.name!="" && obj.name!=undefined){
					if(!perviy){
						nameSpacesObj += "\n  ";
					}
					perviy=false;
					nameSpacesObj += `constexpr uint8_t ${obj.name} = ${obj.id};`;
				}
            });
            nameSpacesObj += '\n};\n';
			
			let nameSpacesType = "namespace tp {\n  ";
			perviy=true;
            types.forEach(type => {
				if(type.name!="" && type.name!=undefined){
					if(!perviy){
						nameSpacesType += "\n  ";
					}
					perviy=false;
					nameSpacesType += `constexpr uint8_t ${type.name} = ${type.id};`;
				}
            });
            nameSpacesType += '\n};\n';
			
            const output = `// Базовые описания объектов (всего: ${objects.length})
// Объекты на карте могут иметь ID, ID+100 (игровые) или ID+200 (статичные)
${nameSpacesType}
${nameSpacesObj}
// описание спрайтов
const ObjectTypeData objectTypes[] PROGMEM = {
  {${objectTypes.join('},\n  {')}}
};`;
            
            document.getElementById('objectsOutput').textContent = output;
            showStatus('Массивы объектов сгенерированы', 'success');
        }

        // Экспорт карты в C++ формат
        function exportMapCpp() {
            if (currentMap.length === 0) {
                showStatus('Карта не создана', 'error');
                return;
            }
            
            const mapName = document.getElementById('mapName').value || 'objectMapLevel1';
            const flatMap = flattenMap();
            
            let output = `// Карта: ${mapWidth}×${mapHeight} блоков (всего: ${flatMap.length})
// ID на карте: 1-99 обычные, 101-199 игровые, 201-255 статичные
const uint8_t ${mapName}[] PROGMEM = {\n    `;
            
            for (let i = 0; i < flatMap.length; i++) {
                output += getNameObj(flatMap[i]);
                if (i < flatMap.length - 1) {
                    output += ', ';
                    if ((i + 1) % 20 === 0) {
                        output += '\n    ';
                    }
                }
            }
            
            output += '\n};';
            
            document.getElementById('mapOutput').textContent = output;
            showStatus('Массив карты сгенерирован', 'success');
        }

        // Алгоритм RLE сжатия
        function compressRLE(array) {
            if (array.length === 0) return [];
            
            const compressed = [];
            let currentValue = array[0];
            let count = 1;
            let objName="";
            for (let i = 1; i < array.length; i++) {
                if (array[i] === currentValue && count < 255) {
                    count++;
                } else {
					let tpP=0;
					let objT=currentValue;
					if(currentValue>=200){
						let tpP=200;
						let objT=currentValue-200;
					}else if(currentValue>=100){
						let tpP=100;
						let objT=currentValue-100;
					}
					
                    compressed.push(getNameObj(currentValue), count);
                    currentValue = array[i];
                    count = 1;
                }
            }
            compressed.push(getNameObj(currentValue), count);
            
            return compressed;
        }
		
		function getNameObj(idObj){
			let tpP=0;
			let objT=idObj;
			if(idObj>=200){
				tpP=200;
				objT=idObj-200;
			}else if(idObj>=100){
				tpP=100;
				objT=idObj-100;
			}
			let obj=objects.find((element, index, array)=>element.id==objT);
			if(obj==undefined){
				return idObj;
			}else{
				if(obj.name=="" || obj.name==undefined){
					return idObj;
				}else{
					return "obj::"+obj.name+((tpP>0)?("+"+tpP):(""));
				}
			}
		}
		
        // Экспорт сжатой карты в C++ формат
        function exportCompressedMapCpp() {
            if (currentMap.length === 0) {
                showStatus('Карта не создана', 'error');
                return;
            }
            
            const mapName = document.getElementById('compressedMapName').value || 'compressedMapLevel1';
            const flatMap = flattenMap();
            const compressed = compressRLE(flatMap);
            
            // Обновляем статистику сжатия
            const originalSize = flatMap.length;
            const compressedSize = compressed.length;
            const compressionPercent = Math.round((1 - compressedSize / originalSize) * 100);
            
            document.getElementById('originalSize').textContent = originalSize;
            document.getElementById('compressedSize').textContent = compressedSize;
            document.getElementById('compressionPercent').textContent = compressionPercent + '%';
            
            let output = `// Сжатая карта (RLE): ${mapWidth}×${mapHeight} блоков
// Формат: [ID объекта, количество повторений, ID объекта, количество повторений, ...]
// Исходный размер: ${originalSize} байт, сжатый: ${compressedSize} байт (сжатие: ${compressionPercent}%)
const uint8_t ${mapName}[] PROGMEM = {\n    `;
            
            for (let i = 0; i < compressed.length; i++) {
                output += compressed[i];
                if (i < compressed.length - 1) {
                    output += ', ';
                    if ((i + 1) % 20 === 0) {
                        output += '\n    ';
                    }
                }
            }
            
            output += '\n};';
            
            document.getElementById('compressedMapOutput').textContent = output;
            showStatus(`Сжатый массив карты сгенерирован (сжатие: ${compressionPercent}%)`, 'success');
        }

        // Показать вкладку
        function showTab(tabName) {
            document.querySelectorAll('.tab-content').forEach(tab => {
                tab.classList.remove('active');
            });
            
            document.querySelectorAll('.tab').forEach(tab => {
                tab.classList.remove('active');
            });
            
            document.getElementById(`tab-${tabName}`).classList.add('active');
            document.querySelector(`.tab[onclick="showTab('${tabName}')"]`).classList.add('active');
        }

        // Показать статус
        function showStatus(message, type) {
            const statusDiv = document.getElementById('status');
            statusDiv.textContent = message;
            statusDiv.className = `status ${type}`;
            
            setTimeout(() => {
                statusDiv.className = 'status';
            }, 3000);
        }
