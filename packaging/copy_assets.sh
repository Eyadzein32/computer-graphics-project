# copies what the game needs to run into the folder $1
copy_assets() {
    cp -R assets "$1/"
    cp assets/sounds/CREDITS.txt "$1/CREDITS.txt"
    find "$1" -name .DS_Store -delete
}
