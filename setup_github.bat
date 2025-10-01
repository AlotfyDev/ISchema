@echo off
REM ============================================================================
REM ISchema Framework - GitHub Repository Setup Script
REM ============================================================================
REM This script helps set up the ISchema Framework repository on GitHub
REM Run this script from the ISchema framework directory
REM ============================================================================

setlocal enabledelayedexpansion

echo ============================================================================
echo ISchema Framework - GitHub Repository Setup
echo ============================================================================
echo.

REM Check if we're in the right directory
if not exist "README.md" (
    echo ❌ Error: README.md not found!
    echo Please run this script from the ISchema framework directory.
    echo.
    pause
    exit /b 1
)

if not exist "src" (
    echo ❌ Error: src directory not found!
    echo Please run this script from the ISchema framework directory.
    echo.
    pause
    exit /b 1
)

echo ✅ Framework files detected successfully!
echo.

REM Check if git is available
git --version >nul 2>&1
if errorlevel 1 (
    echo ❌ Error: Git is not installed or not in PATH!
    echo Please install Git from https://git-scm.com/download/win
    echo.
    pause
    exit /b 1
)

echo ✅ Git detected successfully!
echo.

REM Check if repository already exists
if exist ".git" (
    echo ⚠️  Git repository already exists in this directory.
    echo    Would you like to continue? This may overwrite existing git history.
    echo.
    set /p choice="Continue? (y/N): "
    if /i not "!choice!"=="y" (
        echo Operation cancelled.
        pause
        exit /b 0
    )
    echo.
)

REM Initialize git repository
echo 🔄 Initializing Git repository...
git init
if errorlevel 1 (
    echo ❌ Error: Failed to initialize Git repository!
    pause
    exit /b 1
)

echo ✅ Git repository initialized successfully!
echo.

REM Set up remote origin
echo 🔄 Setting up GitHub remote origin...
git remote add origin https://github.com/AlotfyDev/ISchema.git
if errorlevel 1 (
    echo ⚠️  Warning: Failed to add remote origin. It may already exist.
    echo    You can manually set it later with:
    echo    git remote add origin https://github.com/AlotfyDev/ISchema.git
)

echo ✅ Remote origin configured!
echo.

REM Set main branch
echo 🔄 Setting up main branch...
git branch -M main
if errorlevel 1 (
    echo ❌ Error: Failed to set main branch!
    pause
    exit /b 1
)

echo ✅ Main branch set successfully!
echo.

REM Add all files
echo 🔄 Adding all framework files to Git...
git add .
if errorlevel 1 (
    echo ❌ Error: Failed to add files to Git!
    pause
    exit /b 1
)

echo ✅ Files added successfully!
echo.

REM Commit files
echo 🔄 Committing files to local repository...
git commit -m "Initial commit: Complete ISchema Framework

- Add stateless toolbox layer with pure logic methods
- Implement abstract ISchemaV2 interface for schema unification
- Create stateful layer using toolbox internally with default parameters
- Add C-style struct support for interprocess shared memory compatibility
- Implement schema registry system for interprocess schema sharing
- Optimize for reduced parsing between interprocess applications
- Update existing concrete classes to use new architecture
- Refactor SchemaManager to work with new stateless/stateful pattern
- Add comprehensive documentation (Architecture Guide, Development Plan, File Structure)
- Include usage examples and migration utilities

Framework provides:
- Zero-copy operations for high-performance applications
- Windows FileMaps integration for shared memory
- Schema registry for interprocess communication
- Backward compatibility with existing ISchema code
- Enterprise-grade architecture with stateless design"
if errorlevel 1 (
    echo ❌ Error: Failed to commit files!
    pause
    exit /b 1
)

echo ✅ Files committed successfully!
echo.

REM Push to GitHub
echo 🔄 Pushing to GitHub repository...
echo.
echo ⚠️  IMPORTANT: Make sure you have:
echo    1. Created the repository at https://github.com/AlotfyDev/ISchema
echo    2. Set it as PRIVATE repository
echo    3. Your GitHub credentials are configured
echo.
echo Press any key to continue with push to GitHub...
pause >nul

git push -u origin main
if errorlevel 1 (
    echo.
    echo ❌ Error: Failed to push to GitHub!
    echo.
    echo Possible solutions:
    echo 1. Check if the repository exists on GitHub
    echo 2. Verify your GitHub credentials
    echo 3. Ensure you have write access to AlotfyDev/ISchema
    echo 4. Check your internet connection
    echo.
    echo You can manually push later with:
    echo git push -u origin main
    echo.
    pause
    exit /b 1
)

echo.
echo 🎉 SUCCESS! Framework uploaded to GitHub successfully!
echo.
echo ============================================================================
echo Repository URL: https://github.com/AlotfyDev/ISchema
echo Documentation:  https://github.com/AlotfyDev/ISchema/blob/main/README.md
echo ============================================================================
echo.
echo Next steps:
echo 1. Verify all files are on GitHub
echo 2. Set up branch protection rules
echo 3. Add repository topics (c-plus-plus, schema-management, etc.)
echo 4. Configure GitHub Actions for CI/CD (optional)
echo 5. Add collaborators if needed
echo.
echo Setup complete! 🚀
echo.

pause