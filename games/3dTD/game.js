// 3D Tower Defense Game - Wireframe Edition with Towers, Enemies, and Upgrades
class Game {
    constructor() {
        // Scene setup
        this.scene = new THREE.Scene();
        this.scene.background = new THREE.Color(0x000000);
        
        this.canvas = document.getElementById('canvas');
        this.camera = new THREE.PerspectiveCamera(75, window.innerWidth / window.innerHeight, 0.1, 10000);
        this.camera.position.set(25, 25, 25);
        this.camera.lookAt(0, 0, 0);
        
        this.renderer = new THREE.WebGLRenderer({ canvas: this.canvas, antialias: true });
        this.renderer.setSize(window.innerWidth, window.innerHeight);
        this.renderer.shadowMap.enabled = true;
        
        // Game state
        this.gold = 200;
        this.health = 30;
        this.waveNumber = 0;
        this.gameRunning = false;
        this.selectedTowerType = 'basic';
        this.previewTower = null;
        this.previewRange = null;
        this.mousePos = new THREE.Vector2();
        this.canPlaceTower = true;
        
        this.towers = [];
        this.enemies = [];
        this.projectiles = [];
        this.path = [];
        
        this.gridSize = 50;
        this.cellSize = 1;
        
        // Upgrades
        this.upgrades = {
            towerDamage: 0,
            towerSpeed: 0,
            towerRange: 0,
            enemyHealth: 0
        };
        
        // Tower types
        this.towerTypes = {
            basic: {
                name: 'Basic Tower',
                cost: 50,
                range: 10,
                fireRate: 1000,
                damage: 10,
                color: 0x00ff00,
                geometry: 'cone'
            },
            rapid: {
                name: 'Rapid Tower',
                cost: 75,
                range: 8,
                fireRate: 400,
                damage: 5,
                color: 0x00ffff,
                geometry: 'cylinder'
            },
            sniper: {
                name: 'Sniper Tower',
                cost: 100,
                range: 20,
                fireRate: 2000,
                damage: 25,
                color: 0xff00ff,
                geometry: 'pyramid'
            },
            splash: {
                name: 'Splash Tower',
                cost: 120,
                range: 12,
                fireRate: 1500,
                damage: 15,
                splashRadius: 5,
                color: 0xffff00,
                geometry: 'sphere'
            }
        };
        
        // Enemy types
        this.enemyTypes = {
            weak: {
                name: 'Weak',
                health: 20,
                speed: 0.12,
                reward: 5,
                color: 0xff6666,
                size: 0.6
            },
            normal: {
                name: 'Normal',
                health: 30,
                speed: 0.1,
                reward: 10,
                color: 0xff0000,
                size: 0.8
            },
            strong: {
                name: 'Strong',
                health: 60,
                speed: 0.08,
                reward: 25,
                color: 0xcc0000,
                size: 1.2
            },
            fast: {
                name: 'Fast',
                health: 15,
                speed: 0.18,
                reward: 15,
                color: 0xff9999,
                size: 0.5
            },
            tank: {
                name: 'Tank',
                health: 100,
                speed: 0.05,
                reward: 40,
                color: 0x660000,
                size: 1.5
            }
        };
        
        this.init();
        this.setupEventListeners();
        this.animate();
    }
    
    init() {
        // Create grid/ground
        this.createGround();
        this.createPath();
        this.createLights();
        
        window.addEventListener('resize', () => this.onWindowResize());
    }
    
    createGround() {
        const gridHelper = new THREE.GridHelper(this.gridSize, this.gridSize, 0x00ff00, 0x003300);
        this.scene.add(gridHelper);
        
        // Ground plane (invisible)
        const geometry = new THREE.PlaneGeometry(this.gridSize, this.gridSize);
        const material = new THREE.MeshStandardMaterial({ color: 0x001100, transparent: true, opacity: 0.3 });
        const ground = new THREE.Mesh(geometry, material);
        ground.rotation.x = -Math.PI / 2;
        ground.receiveShadow = true;
        this.scene.add(ground);
    }
    
    createPath() {
        // Simple path for enemies
        this.path = [
            new THREE.Vector3(-20, 0, -20),
            new THREE.Vector3(-20, 0, 0),
            new THREE.Vector3(0, 0, 0),
            new THREE.Vector3(20, 0, 0),
            new THREE.Vector3(20, 0, 20)
        ];
        
        // Draw path
        for (let i = 0; i < this.path.length - 1; i++) {
            const lineGeometry = new THREE.BufferGeometry();
            lineGeometry.setAttribute('position', new THREE.BufferAttribute(new Float32Array([
                this.path[i].x, this.path[i].y + 0.1, this.path[i].z,
                this.path[i + 1].x, this.path[i + 1].y + 0.1, this.path[i + 1].z
            ]), 3));
            
            const lineMaterial = new THREE.LineBasicMaterial({ color: 0xffff00, linewidth: 2 });
            const line = new THREE.Line(lineGeometry, lineMaterial);
            this.scene.add(line);
        }
    }
    
    createLights() {
        const ambientLight = new THREE.AmbientLight(0xffffff, 0.6);
        this.scene.add(ambientLight);
        
        const directionalLight = new THREE.DirectionalLight(0xffffff, 0.6);
        directionalLight.position.set(10, 20, 10);
        directionalLight.castShadow = true;
        this.scene.add(directionalLight);
    }
    
    getGeometry(type) {
        switch(type) {
            case 'cone':
                return new THREE.ConeGeometry(1, 3, 8);
            case 'cylinder':
                return new THREE.CylinderGeometry(0.8, 0.8, 2.5, 8);
            case 'pyramid':
                return new THREE.ConeGeometry(1.2, 4, 4);
            case 'sphere':
                return new THREE.SphereGeometry(1, 8, 8);
            default:
                return new THREE.ConeGeometry(1, 3, 8);
        }
    }
    
    createPreviewTower(position) {
        // Remove old preview
        if (this.previewTower) {
            this.scene.remove(this.previewTower);
            this.previewTower = null;
        }
        if (this.previewRange) {
            this.scene.remove(this.previewRange);
            this.previewRange = null;
        }
        
        const towerData = this.towerTypes[this.selectedTowerType];
        const range = towerData.range + (this.upgrades.towerRange * 2);
        
        // Create preview tower
        const material = new THREE.MeshBasicMaterial({ 
            color: towerData.color, 
            wireframe: true,
            opacity: 0.7,
            transparent: true
        });
        const preview = new THREE.Mesh(this.getGeometry(towerData.geometry), material);
        preview.position.copy(position);
        this.previewTower = preview;
        this.scene.add(preview);
        
        // Create range circle
        const ringGeometry = new THREE.BufferGeometry();
        const segments = 64;
        const points = [];
        
        for (let i = 0; i <= segments; i++) {
            const angle = (i / segments) * Math.PI * 2;
            const x = position.x + Math.cos(angle) * range;
            const z = position.z + Math.sin(angle) * range;
            points.push(x, 0.15, z);
        }
        
        ringGeometry.setAttribute('position', new THREE.BufferAttribute(new Float32Array(points), 3));
        
        const ringMaterial = new THREE.LineBasicMaterial({ 
            color: towerData.color,
            opacity: 0.5,
            transparent: true,
            linewidth: 1
        });
        
        const ring = new THREE.Line(ringGeometry, ringMaterial);
        this.previewRange = ring;
        this.scene.add(ring);
    }
    
    updatePreviewPosition(position) {
        if (!this.previewTower) return;
        
        const towerData = this.towerTypes[this.selectedTowerType];
        const range = towerData.range + (this.upgrades.towerRange * 2);
        
        // Update tower position
        this.previewTower.position.copy(position);
        
        // Update range circle position
        const ringGeometry = new THREE.BufferGeometry();
        const segments = 64;
        const points = [];
        
        for (let i = 0; i <= segments; i++) {
            const angle = (i / segments) * Math.PI * 2;
            const x = position.x + Math.cos(angle) * range;
            const z = position.z + Math.sin(angle) * range;
            points.push(x, 0.15, z);
        }
        
        ringGeometry.setAttribute('position', new THREE.BufferAttribute(new Float32Array(points), 3));
        this.previewRange.geometry = ringGeometry;
        this.previewRange.position.copy(position);
    }
    
    removePreview() {
        if (this.previewTower) {
            this.scene.remove(this.previewTower);
            this.previewTower = null;
        }
        if (this.previewRange) {
            this.scene.remove(this.previewRange);
            this.previewRange = null;
        }
    }
    
    createTower(position, towerType = 'basic') {
        const towerData = this.towerTypes[towerType];
        
        if (this.gold < towerData.cost) {
            alert('Not enough gold! Need ' + towerData.cost);
            return null;
        }
        
        this.gold -= towerData.cost;
        
        const tower = {
            type: towerType,
            position: position.clone(),
            geometry: this.getGeometry(towerData.geometry),
            color: towerData.color,
            range: towerData.range + (this.upgrades.towerRange * 2),
            fireRate: Math.max(100, towerData.fireRate - (this.upgrades.towerSpeed * 100)),
            lastFired: 0,
            damage: towerData.damage + (this.upgrades.towerDamage * 2),
            mesh: null,
            splashRadius: towerData.splashRadius || 0,
            level: 1
        };
        
        const material = new THREE.MeshBasicMaterial({ color: tower.color, wireframe: true });
        tower.mesh = new THREE.Mesh(tower.geometry, material);
        tower.mesh.position.copy(position);
        tower.mesh.castShadow = true;
        this.scene.add(tower.mesh);
        
        this.towers.push(tower);
        return tower;
    }
    
    upgradeTower(towerIndex) {
        if (towerIndex >= this.towers.length) return;
        
        const tower = this.towers[towerIndex];
        const upgradeCost = 50 + (tower.level * 25);
        
        if (this.gold < upgradeCost) {
            alert('Not enough gold to upgrade! Need ' + upgradeCost);
            return;
        }
        
        this.gold -= upgradeCost;
        tower.level++;
        tower.damage += 5;
        tower.range += 2;
        tower.fireRate = Math.max(100, tower.fireRate - 100);
        
        // Change tower color to show upgrade
        tower.mesh.material.color.setHex(tower.color);
        tower.mesh.scale.multiplyScalar(1.1);
    }
    
    createEnemy(enemyType = 'normal') {
        const enemyData = this.enemyTypes[enemyType];
        
        const enemy = {
            type: enemyType,
            position: this.path[0].clone(),
            pathIndex: 0,
            speed: enemyData.speed,
            health: enemyData.health + (this.upgrades.enemyHealth * 5),
            maxHealth: enemyData.health + (this.upgrades.enemyHealth * 5),
            reward: enemyData.reward,
            geometry: new THREE.BoxGeometry(enemyData.size, enemyData.size, enemyData.size),
            color: enemyData.color,
            mesh: null,
            progress: 0,
            name: enemyData.name
        };
        
        const material = new THREE.MeshBasicMaterial({ color: enemy.color, wireframe: true });
        enemy.mesh = new THREE.Mesh(enemy.geometry, material);
        enemy.mesh.position.copy(enemy.position);
        enemy.mesh.castShadow = true;
        this.scene.add(enemy.mesh);
        
        this.enemies.push(enemy);
        return enemy;
    }
    
    createProjectile(start, target, towerType = 'basic') {
        const projectile = {
            position: start.clone(),
            target: target,
            speed: 0.5,
            damage: this.towers.find(t => t.type === towerType)?.damage || 10,
            geometry: new THREE.SphereGeometry(0.2, 8, 8),
            color: 0x00ffff,
            mesh: null,
            splashRadius: this.towers.find(t => t.type === towerType)?.splashRadius || 0,
            towerType: towerType
        };
        
        const material = new THREE.MeshBasicMaterial({ color: projectile.color, wireframe: true });
        projectile.mesh = new THREE.Mesh(projectile.geometry, material);
        projectile.mesh.position.copy(projectile.position);
        this.scene.add(projectile.mesh);
        
        this.projectiles.push(projectile);
        return projectile;
    }
    
    updateEnemies() {
        for (let i = this.enemies.length - 1; i >= 0; i--) {
            const enemy = this.enemies[i];
            
            if (enemy.pathIndex < this.path.length - 1) {
                const currentWaypoint = this.path[enemy.pathIndex];
                const nextWaypoint = this.path[enemy.pathIndex + 1];
                
                const direction = new THREE.Vector3().subVectors(nextWaypoint, currentWaypoint);
                const distance = direction.length();
                direction.normalize();
                
                enemy.progress += enemy.speed / distance;
                
                if (enemy.progress >= 1) {
                    enemy.pathIndex++;
                    enemy.progress = 0;
                }
                
                if (enemy.pathIndex < this.path.length) {
                    const current = this.path[enemy.pathIndex];
                    const next = this.path[Math.min(enemy.pathIndex + 1, this.path.length - 1)];
                    enemy.position.lerpVectors(current, next, enemy.progress);
                    enemy.mesh.position.copy(enemy.position);
                }
            } else {
                this.health--;
                this.scene.remove(enemy.mesh);
                this.enemies.splice(i, 1);
            }
            
            if (enemy.health <= 0) {
                this.gold += enemy.reward;
                this.scene.remove(enemy.mesh);
                this.enemies.splice(i, 1);
            }
        }
    }
    
    updateTowers() {
        const now = Date.now();
        
        for (let tower of this.towers) {
            let targetEnemy = null;
            let minDistance = tower.range;
            
            for (let enemy of this.enemies) {
                const distance = tower.position.distanceTo(enemy.position);
                if (distance < minDistance) {
                    minDistance = distance;
                    targetEnemy = enemy;
                }
            }
            
            if (targetEnemy && now - tower.lastFired > tower.fireRate) {
                this.createProjectile(tower.position.clone(), targetEnemy, tower.type);
                tower.lastFired = now;
            }
        }
    }
    
    updateProjectiles() {
        for (let i = this.projectiles.length - 1; i >= 0; i--) {
            const projectile = this.projectiles[i];
            const direction = new THREE.Vector3().subVectors(projectile.target.position, projectile.position);
            const distance = direction.length();
            
            if (distance < 1) {
                projectile.target.health -= projectile.damage;
                
                // Splash damage
                if (projectile.splashRadius > 0) {
                    for (let enemy of this.enemies) {
                        const splashDist = enemy.position.distanceTo(projectile.target.position);
                        if (splashDist < projectile.splashRadius && enemy !== projectile.target) {
                            enemy.health -= projectile.damage * 0.5;
                        }
                    }
                }
                
                this.scene.remove(projectile.mesh);
                this.projectiles.splice(i, 1);
            } else {
                direction.normalize();
                projectile.position.addScaledVector(direction, projectile.speed);
                projectile.mesh.position.copy(projectile.position);
            }
        }
    }
    
    updateCameraPosition() {
        if (!this.cameraControls) return;
        
        const distance = this.cameraControls.cameraDistance;
        const height = this.cameraControls.cameraHeight;
        const angleX = this.cameraControls.rotation.x;
        const angleY = this.cameraControls.rotation.y;
        
        this.camera.position.x = Math.sin(angleY) * Math.cos(angleX) * distance;
        this.camera.position.y = Math.sin(angleX) * distance + height;
        this.camera.position.z = Math.cos(angleY) * Math.cos(angleX) * distance;
        
        this.camera.lookAt(0, 0, 0);
    }
    
    startWave() {
        if (this.gameRunning) return;
        
        this.gameRunning = true;
        this.waveNumber++;
        this.upgrades.enemyHealth++;
        
        // Mix of different enemy types
        const baseEnemies = 3 + this.waveNumber;
        const enemies = [
            { type: 'weak', count: baseEnemies },
            { type: 'normal', count: Math.floor(baseEnemies * 0.5) },
            { type: 'fast', count: Math.floor(baseEnemies * 0.3) },
        ];
        
        if (this.waveNumber > 5) enemies.push({ type: 'strong', count: 1 });
        if (this.waveNumber > 10) enemies.push({ type: 'tank', count: 1 });
        
        let delay = 0;
        for (let enemyGroup of enemies) {
            for (let i = 0; i < enemyGroup.count; i++) {
                setTimeout(() => this.createEnemy(enemyGroup.type), delay);
                delay += 800;
            }
        }
        
        setTimeout(() => {
            this.gameRunning = false;
        }, delay + 3000);
    }
    
    setupEventListeners() {
        // Tower type buttons
        document.getElementById('towerBasic').addEventListener('click', () => {
            this.selectedTowerType = 'basic';
            this.updateTowerButtons();
            this.createPreviewTower(new THREE.Vector3(0, 0, 0));
        });
        
        document.getElementById('towerRapid').addEventListener('click', () => {
            this.selectedTowerType = 'rapid';
            this.updateTowerButtons();
            this.createPreviewTower(new THREE.Vector3(0, 0, 0));
        });
        
        document.getElementById('towerSniper').addEventListener('click', () => {
            this.selectedTowerType = 'sniper';
            this.updateTowerButtons();
            this.createPreviewTower(new THREE.Vector3(0, 0, 0));
        });
        
        document.getElementById('towerSplash').addEventListener('click', () => {
            this.selectedTowerType = 'splash';
            this.updateTowerButtons();
            this.createPreviewTower(new THREE.Vector3(0, 0, 0));
        });
        
        // Upgrade buttons
        document.getElementById('upgradeDamage').addEventListener('click', () => {
            if (this.gold >= 100) {
                this.gold -= 100;
                this.upgrades.towerDamage++;
                this.updateAllTowerStats();
            }
        });
        
        document.getElementById('upgradeSpeed').addEventListener('click', () => {
            if (this.gold >= 100) {
                this.gold -= 100;
                this.upgrades.towerSpeed++;
                this.updateAllTowerStats();
            }
        });
        
        document.getElementById('upgradeRange').addEventListener('click', () => {
            if (this.gold >= 100) {
                this.gold -= 100;
                this.upgrades.towerRange++;
                this.updateAllTowerStats();
                // Update preview if it exists
                if (this.previewTower) {
                    this.updatePreviewPosition(this.previewTower.position);
                }
            }
        });
        
        document.getElementById('startWave').addEventListener('click', () => this.startWave());
        document.getElementById('resetGame').addEventListener('click', () => location.reload());
        
        // Canvas mouse events
        this.canvas.addEventListener('mousemove', (e) => this.onCanvasMouseMove(e));
        this.canvas.addEventListener('click', (e) => this.onCanvasClick(e));
        this.canvas.addEventListener('mouseleave', () => this.removePreview());
        
        // Camera rotation controls
        this.cameraControls = {
            isRotating: false,
            previousMousePosition: { x: 0, y: 0 },
            cameraDistance: 35,
            cameraHeight: 25,
            rotation: { x: 0, y: 0 },
            minDistance: 20,
            maxDistance: 60
        };
        
        document.addEventListener('mousedown', (e) => {
            if (e.button === 2 || e.button === 1) {
                this.cameraControls.isRotating = true;
                this.cameraControls.previousMousePosition = { x: e.clientX, y: e.clientY };
                e.preventDefault();
            }
        });
        
        document.addEventListener('mousemove', (e) => {
            if (this.cameraControls.isRotating) {
                const deltaX = e.clientX - this.cameraControls.previousMousePosition.x;
                const deltaY = e.clientY - this.cameraControls.previousMousePosition.y;
                
                this.cameraControls.rotation.y += deltaX * 0.005;
                this.cameraControls.rotation.x += deltaY * 0.005;
                
                this.cameraControls.rotation.x = Math.max(-Math.PI / 2.5, Math.min(Math.PI / 2.5, this.cameraControls.rotation.x));
                
                this.cameraControls.previousMousePosition = { x: e.clientX, y: e.clientY };
                this.updateCameraPosition();
            }
        });
        
        document.addEventListener('mouseup', () => {
            this.cameraControls.isRotating = false;
        });
        
        document.addEventListener('wheel', (e) => {
            e.preventDefault();
            this.cameraControls.cameraDistance += e.deltaY * 0.05;
            this.cameraControls.cameraDistance = Math.max(
                this.cameraControls.minDistance, 
                Math.min(this.cameraControls.maxDistance, this.cameraControls.cameraDistance)
            );
            this.updateCameraPosition();
        }, { passive: false });
        
        document.addEventListener('contextmenu', (e) => e.preventDefault());
        
        window.addEventListener('keydown', (e) => {
            if (e.code === 'Space') {
                this.startWave();
                e.preventDefault();
            }
        });
    }
    
    onCanvasMouseMove(event) {
        const rect = this.canvas.getBoundingClientRect();
        const mouse = new THREE.Vector2(
            (event.clientX - rect.left) / rect.width * 2 - 1,
            -(event.clientY - rect.top) / rect.height * 2 + 1
        );
        
        const raycaster = new THREE.Raycaster();
        raycaster.setFromCamera(mouse, this.camera);
        
        const plane = new THREE.Plane(new THREE.Vector3(0, 1, 0), 0);
        const intersection = new THREE.Vector3();
        raycaster.ray.intersectPlane(plane, intersection);
        
        if (Math.abs(intersection.x) < this.gridSize / 2 && Math.abs(intersection.z) < this.gridSize / 2) {
            if (this.previewTower) {
                this.updatePreviewPosition(intersection);
            }
        }
    }
    
    updateTowerButtons() {
        document.getElementById('towerBasic').classList.toggle('active', this.selectedTowerType === 'basic');
        document.getElementById('towerRapid').classList.toggle('active', this.selectedTowerType === 'rapid');
        document.getElementById('towerSniper').classList.toggle('active', this.selectedTowerType === 'sniper');
        document.getElementById('towerSplash').classList.toggle('active', this.selectedTowerType === 'splash');
    }
    
    updateAllTowerStats() {
        for (let tower of this.towers) {
            tower.damage = this.towerTypes[tower.type].damage + (this.upgrades.towerDamage * 2) + (tower.level - 1) * 5;
            tower.range = this.towerTypes[tower.type].range + (this.upgrades.towerRange * 2);
            tower.fireRate = Math.max(100, this.towerTypes[tower.type].fireRate - (this.upgrades.towerSpeed * 100));
        }
    }
    
    onCanvasClick(event) {
        const rect = this.canvas.getBoundingClientRect();
        const mouse = new THREE.Vector2(
            (event.clientX - rect.left) / rect.width * 2 - 1,
            -(event.clientY - rect.top) / rect.height * 2 + 1
        );
        
        const raycaster = new THREE.Raycaster();
        raycaster.setFromCamera(mouse, this.camera);
        
        const plane = new THREE.Plane(new THREE.Vector3(0, 1, 0), 0);
        const intersection = new THREE.Vector3();
        raycaster.ray.intersectPlane(plane, intersection);
        
        if (Math.abs(intersection.x) < this.gridSize / 2 && Math.abs(intersection.z) < this.gridSize / 2) {
            this.createTower(intersection, this.selectedTowerType);
        }
    }
    
    updateUI() {
        document.getElementById('gold').textContent = this.gold;
        document.getElementById('health').textContent = this.health;
        document.getElementById('wave').textContent = this.waveNumber;
        document.getElementById('towerCount').textContent = this.towers.length;
        document.getElementById('enemyCount').textContent = this.enemies.length;
        
        const towerData = this.towerTypes[this.selectedTowerType];
        document.getElementById('towerInfo').textContent = 
            towerData.name + ' ($' + towerData.cost + ')';
    }
    
    onWindowResize() {
        this.camera.aspect = window.innerWidth / window.innerHeight;
        this.camera.updateProjectionMatrix();
        this.renderer.setSize(window.innerWidth, window.innerHeight);
    }
    
    animate() {
        requestAnimationFrame(() => this.animate());
        
        this.updateEnemies();
        this.updateTowers();
        this.updateProjectiles();
        this.updateCameraPosition();
        this.updateUI();
        
        if (this.health <= 0) {
            alert('Game Over! Final Wave: ' + this.waveNumber + '\nFinal Gold: ' + this.gold);
            location.reload();
        }
        
        this.renderer.render(this.scene, this.camera);
    }
}

// Start the game
const game = new Game();